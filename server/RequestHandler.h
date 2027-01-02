#pragma once

#include <crow.h>

class LiveSession;

// Run one request of the web client and build its response
crow::json::wvalue handleRequest(const crow::json::rvalue& req, LiveSession& live);
