#pragma once

// Command-line interface, used when the binary runs as `erazer` or with a
// lighting command (e.g. `erazer-control ripple 80`). No GUI is created.
namespace Cli {
bool wanted(int argc, char **argv);
int run(int argc, char **argv);
}
