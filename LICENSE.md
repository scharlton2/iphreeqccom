# License

IPhreeqcCOM is scientific software of the U.S. Geological Survey (USGS).
In the United States, original works of the U.S. Government are not eligible
for copyright protection and are in the public domain. USGS also waives
copyright and related rights worldwide to the fullest extent permitted by law.

The USGS-authored portions of this repository are released under
[The Unlicense](https://unlicense.org/), which is OSI-approved. The traditional
USGS User Rights Notice is retained in
[`phreeqc3-doc/NOTICE.TXT`](phreeqc3-doc/NOTICE.TXT) and is installed with the
Windows packages.

Third-party components keep their own licenses, listed below.

## The Unlicense

This is free and unencumbered software released into the public domain.

Anyone is free to copy, modify, publish, use, compile, sell, or
distribute this software, either in source code form or as a compiled
binary, for any purpose, commercial or non-commercial, and by any
means.

In jurisdictions that recognize copyright laws, the author or authors
of this software dedicate any and all copyright interest in the
software to the public domain. We make this dedication for the benefit
of the public at large and to the detriment of our heirs and
successors. We intend this dedication to be an overt act of
relinquishment in perpetuity of all present and future rights to this
software under copyright law.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.

For more information, please refer to <https://unlicense.org/>

## Third-party components

These components are not covered by The Unlicense. Redistributions must keep
the notices required by each license.

### SUNDIALS / CVODE

Files under `IPhreeqcCOM/IPhreeqc/phreeqcpp/` that carry the Lawrence Livermore
National Laboratory SUNDIALS copyright (including `cvode.*`, `cvdense.*`,
`dense.*`, `nvector*.*`, `sundials*.*`, and `smalldense.*`) are:

Copyright (c) 2002, The Regents of the University of California.
Produced at the Lawrence Livermore National Laboratory.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the conditions in those source
headers are met. Those files use a BSD-style license.

### ZedGraph

The Windows installer ships `ZedGraph.dll`, a .NET charting library licensed
under the GNU Lesser General Public License version 2.1. Source is available
from [ZedGraph/ZedGraph](https://github.com/ZedGraph/ZedGraph).

### p2c runtime fragments

`PBasic.h` and `PBasic.cpp` include runtime fragments from p2c, the
Pascal-to-C translator:

"p2c" Copyright (C) 1989, 1990, 1991 Free Software Foundation.
By Dave Gillespie. This file may be copied, modified, etc. in any way.
It is not restricted by the licence agreement accompanying p2c itself.
