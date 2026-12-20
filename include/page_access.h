// Shared glue between the indexes and the buffer pool.
#pragma once
#include <functional>

// Every page touch an index makes goes through this callback: (page_id, is_write).
using AccessFn = std::function<void(int page_id, bool is_write)>;