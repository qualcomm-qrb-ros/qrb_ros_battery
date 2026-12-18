/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include "qrb_battery_client/battery_client.hpp"

#include <fstream>
#include <iostream>

const char * const SERVER_BUS_NAME = "in.battery_server";
const char * const INTERFACE_NAME = "in.battery_server.system";
const char * const SERVER_OBJECT_PATH_NAME = "/in/battery_system/server";
const char * const METHOD_NAME = "get_battery_stats";

namespace qrb
{
namespace battery_client
{
bool BatteryClient::init_connection()
{
  DBusError dbus_error;
  dbus_error_init(&dbus_error);
  _conn = dbus_bus_get(DBUS_BUS_SYSTEM, &dbus_error);

  if (dbus_error_is_set(&dbus_error))
    print_dus_error(dbus_error);

  return _conn == NULL ? false : true;
}

BatteryClient::~BatteryClient()
{
  close_connection();
}

void BatteryClient::close_connection()
{
  if (_conn != NULL) {
    dbus_connection_unref(_conn);
    _conn = NULL;
  }
}

bool BatteryClient::get_server_msg(std::unique_ptr<std::string> & msg)
{
  DBusMessage * request;
  DBusError error;
  DBusPendingCall * pending = NULL;
  dbus_error_init(&error);

  // Constructs a new message to invoke a method on a remote object
  if ((request = dbus_message_new_method_call(
           SERVER_BUS_NAME, SERVER_OBJECT_PATH_NAME, INTERFACE_NAME, METHOD_NAME)) == NULL) {
    fprintf(stderr, "Error in dbus_message_new_method_call\n");
    return false;
  }

  // Queues a message to send, as with dbus_connection_send()
  bool sent = dbus_connection_send_with_reply(_conn, request, &pending, -1);
  dbus_message_unref(request);
  if (!sent || pending == NULL) {
    fprintf(stderr, "Error in dbus_connection_send_with_reply\n");
    return false;
  }

  dbus_connection_flush(_conn);

  // Wait for reply
  dbus_pending_call_block(pending);

  // Get the reply and release pending call
  DBusMessage * reply = dbus_pending_call_steal_reply(pending);
  dbus_pending_call_unref(pending);
  if (reply == NULL) {
    fprintf(stderr, "Error in dbus_pending_call_steal_reply\n");
    return false;
  }

  // An error reply (e.g. ServiceUnknown) also carries a string argument
  if (dbus_set_error_from_message(&error, reply)) {
    print_dus_error(error);
    dbus_message_unref(reply);
    return false;
  }

  char * raw_cstr;
  if (!dbus_message_get_args(reply, &error, DBUS_TYPE_STRING, &raw_cstr, DBUS_TYPE_INVALID)) {
    print_dus_error(error);
    dbus_message_unref(reply);
    return false;
  }

  msg = std::make_unique<std::string>(raw_cstr);

  dbus_message_unref(reply);

  return true;
}

bool BatteryClient::get_battery_stats(std::unique_ptr<std::string> & msg)
{
  if (_conn == NULL) {
    return false;
  }
  // A method reply is routed back to the caller without any match rule, so no
  // per-call dbus_bus_add_match: it leaked one rule per call until the bus limit
  // (max_match_rules_per_connection) was reached.
  return get_server_msg(msg);
}

void BatteryClient::print_dus_error(DBusError & dbus_error)
{
  fprintf(stderr, "Get Dbus error: %s\n", dbus_error.message ? dbus_error.message : "unknown");
  dbus_error_free(&dbus_error);
}

}  // namespace battery_client
}  // namespace qrb