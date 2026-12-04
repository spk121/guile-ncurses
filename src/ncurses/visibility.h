/*
  visibility.h

  Copyright 2010, 2026 Free Software Foundation, Inc.

  This file is part of GNU Guile-Ncurses.

  Guile-Ncurses is free software: you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License as
  published by the Free Software Foundation, either version 3 of the
  License, or (at your option) any later version.

  Guile-Ncurses is distributed in the hope that it will be useful, but
  WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with Guile-Ncurses.  If not, see
  <http://www.gnu.org/licenses/>.
*/

#ifndef VISIBILITY_H
#define VISIBILITY_H

/* GUCU_API marks the few functions that Guile looks up by name when
   the Scheme modules call 'load-extension'.  Everything else in the
   library is reached only through the procedures that those
   functions register, so it is marked GUCU_LOCAL, and is not part of
   the library's binary interface.

   On Windows and Cygwin, a DLL exports only what is declared
   dllexport.  Elsewhere, the library is compiled with
   -fvisibility=hidden when the compiler supports it (see
   configure.ac), and GUCU_API restores default visibility.  */

#if defined _WIN32 || defined __CYGWIN__
#define GUCU_HELPER_DLL_IMPORT __declspec(dllimport)
#define GUCU_HELPER_DLL_EXPORT __declspec(dllexport)
#define GUCU_HELPER_DLL_LOCAL
#elif defined HAVE_VISIBILITY && HAVE_VISIBILITY
#define GUCU_HELPER_DLL_IMPORT __attribute__ ((__visibility__ ("default")))
#define GUCU_HELPER_DLL_EXPORT __attribute__ ((__visibility__ ("default")))
#define GUCU_HELPER_DLL_LOCAL  __attribute__ ((__visibility__ ("hidden")))
#else
#define GUCU_HELPER_DLL_IMPORT
#define GUCU_HELPER_DLL_EXPORT
#define GUCU_HELPER_DLL_LOCAL
#endif

#ifdef GUCU_DLL                 /* defined if GUCU is compiled as a DLL */
#ifdef GUCU_DLL_EXPORTS         /* defined if we are building the GUCU DLL */
#define GUCU_API GUCU_HELPER_DLL_EXPORT
#else
#define GUCU_API GUCU_HELPER_DLL_IMPORT
#endif /* GUCU_DLL_EXPORTS */
#else
#define GUCU_API GUCU_HELPER_DLL_EXPORT
#endif /* GUCU_DLL */
#define GUCU_LOCAL GUCU_HELPER_DLL_LOCAL

#endif
