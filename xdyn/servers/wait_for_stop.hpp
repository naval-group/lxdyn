#pragma once

// Blocks until SIGINT or SIGTERM. SIGTERM too, because in the image xdyn is PID 1, which ignores a
// signal it does not handle.
void wait_for_stop();
