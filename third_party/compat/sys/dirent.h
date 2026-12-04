// Compatibility header for ORBISDEV <sys/dirent.h>. libdumper's elf.hpp
// declares its own DIR type, so only struct dirent is provided here (from the
// OpenOrbis libc layout) instead of the full <dirent.h>. Original to this project.
#pragma once
#include <sys/types.h>
#include <bits/dirent.h>
