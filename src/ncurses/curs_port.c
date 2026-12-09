/*
  curs_port.c

  Copyright 2009, 2010, 2011, 2014, 2016, 2019, 2022, 2026 Free Software Foundation, Inc.

  This file is part of GNU Guile-Ncurses.

  Guile-Ncurses is free software: you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License as
  published by the Free Software Foundation, either version 3 of the
  License, or (at your option) any later version.

  Guile-Ncurses is distributed in the hope that it will be useful, but
  WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with Guile-Ncurses.  If not, see
  <http://www.gnu.org/licenses/>.
*/

#include <config.h>

#include <libguile.h>
#include <stdio.h>
#include <unistd.h>

#if HAVE_CURSES_H
#include <curses.h>
#elif HAVE_NCURSES_CURSES_H
#include <ncurses/curses.h>
#elif HAVE_NCURSESW_CURSES_H
#include <ncursesw/curses.h>
#else
#error "No curses.h file included"
#endif

#include "type.h"
#include "curs_port.h"

#ifdef GUCU_USE_COOKIE

#define PORT_ERR (-1)
#define PORT_OK (0)

static ssize_t port_read (void *cookie, char *buf, size_t siz);
static ssize_t port_write (void *cookie, const char *buf, size_t siz);
static int port_seek (void *cookie, off64_t * pos, int whence);
static int port_close (void *cookie);

static cookie_io_functions_t port_funcs;

/* The cookie of a FILE * opened on a Guile port.  An exception thrown
   by the port must not escape a callback, since that would jump out
   of the C library while it uses the stream.  The callbacks catch it
   instead, and keep it here: the stream is closed, and then it is
   thrown again with port_cookie_rethrow.  Once the port has failed,
   the callbacks fail without using it again.  */
struct port_cookie
{
  SCM port;
  int failed;
  SCM key;
  SCM args;
};

/* One port operation, done by a body function under scm_c_catch.  */
struct port_op
{
  struct port_cookie *cookie;
  const char *out;
  size_t siz;
  int byte;
  off64_t pos;
  int whence;
};

static void
port_cookie_init (struct port_cookie *cookie, SCM port)
{
  cookie->port = port;
  cookie->failed = 0;
  cookie->key = SCM_BOOL_F;
  cookie->args = SCM_EOL;
}

static void
port_cookie_rethrow (struct port_cookie *cookie)
{
  if (cookie->failed)
    scm_throw (cookie->key, cookie->args);
}

static SCM
port_op_handler (void *data, SCM key, SCM args)
{
  struct port_cookie *cookie = data;

  cookie->failed = 1;
  cookie->key = key;
  cookie->args = args;
  return SCM_BOOL_F;
}

/* Do BODY with OP, catching any exception.  Return 0 on success, or -1
   if the port failed, now or before.  */
static int
port_op_run (scm_t_catch_body body, struct port_op *op)
{
  struct port_cookie *cookie = op->cookie;

  if (cookie->failed)
    return PORT_ERR;
  scm_c_catch (SCM_BOOL_T, body, op, port_op_handler, cookie, NULL, NULL);
  return cookie->failed ? PORT_ERR : PORT_OK;
}

static SCM
port_read_body (void *data)
{
  struct port_op *op = data;

  op->byte = scm_get_byte_or_eof (op->cookie->port);
  return SCM_UNSPECIFIED;
}

/* Read one byte at a time, so that no more of the port is used than
   getwin needs.  */
static ssize_t
port_read (void *cookie, char *buf, size_t siz)
{
  struct port_op op;

  if (siz < 1)
    return PORT_ERR;

  op.cookie = cookie;
  if (port_op_run (port_read_body, &op) == PORT_ERR)
    return PORT_ERR;

  if (op.byte == EOF)
    return 0;
  buf[0] = op.byte;
  return 1;
}

static SCM
port_write_body (void *data)
{
  struct port_op *op = data;

  scm_c_write (op->cookie->port, op->out, op->siz);
  return SCM_UNSPECIFIED;
}

static ssize_t
port_write (void *cookie, const char *buf, size_t siz)
{
  struct port_op op;

  op.cookie = cookie;
  op.out = buf;
  op.siz = (siz > SSIZE_MAX) ? SSIZE_MAX : siz;
  if (port_op_run (port_write_body, &op) == PORT_ERR)
    return PORT_ERR;

  return op.siz;
}

static SCM
port_seek_body (void *data)
{
  struct port_op *op = data;
  SCM new_pos;

  new_pos = scm_seek (op->cookie->port, scm_from_int64 (op->pos),
                      scm_from_int (op->whence));
  op->pos = scm_to_int64 (new_pos);
  return SCM_UNSPECIFIED;
}

static int
port_seek (void *cookie, off64_t * pos, int whence)
{
  struct port_op op;

  op.cookie = cookie;
  op.pos = *pos;
  op.whence = whence;
  if (port_op_run (port_seek_body, &op) == PORT_ERR)
    return PORT_ERR;

  *pos = op.pos;
  return PORT_OK;
}

/* Closing the FILE * leaves the Guile port open: it belongs to the
   caller.  */
static int
port_close (void *cookie)
{
  (void) cookie;

  return PORT_OK;
}

#else

/* Close the temporary file FP.  */
static void
close_file (void *fp)
{
  fclose ((FILE *) fp);
}

#endif


/* Create a new terminal whose inputs and output are Guile ports */
SCM
gucu_newterm (SCM type, SCM outp, SCM inp)
{
  char *c_type;
  SCREEN *ret;

  /* IMPORTANT! (10/09/2014) Curses's newterm requires that the output
     FILE * is based on a true file.  In the _nc_setupscreen function
     called by newterm, it uses fileno() to extract the file number
     from the output port.

     (That's why this newterm didn't work with the old code based on
     fopencookie().  fopencookie() ports don't necessarily have file
     descriptors.) */

  /* Will throw exception if not a file port. */
  SCM outp_fileno = scm_fileno (outp);
  int c_outp_fileno_orig = scm_to_int (outp_fileno);
  int c_outp_fileno = dup (c_outp_fileno_orig);
  FILE *c_outp;

  if (c_outp_fileno == -1)
    return scm_from_int (2);
  c_outp = fdopen (c_outp_fileno, "wb+");
  if (c_outp == NULL)
    {
      close (c_outp_fileno);
      return scm_from_int (2);
    }

  SCM inp_fileno = scm_fileno (inp);
  int c_inp_fileno_orig = scm_to_int (inp_fileno);
  int c_inp_fileno = dup (c_inp_fileno_orig);
  FILE *c_inp;

  if (c_inp_fileno == -1)
    {
      fclose (c_outp);
      close (c_outp_fileno);
      return scm_from_int (1);
    }

  c_inp = fdopen (c_inp_fileno, "rb");

  if (c_inp == NULL)
    {
      close (c_inp_fileno);
      fclose (c_outp);
      close (c_outp_fileno);
      return scm_from_int (1);
    }

  /* N.B.: Since we've duplicated these file descriptors, we need
     to close the ports on which the originals were based, so that
     there aren't competing reads and writes to those files. */
  scm_close (scm_from_int (c_inp_fileno_orig));
  scm_close (scm_from_int (c_outp_fileno_orig));

  c_type = scm_to_locale_string (type);

  ret = newterm (c_type, c_outp, c_inp);
  free (c_type);
  if (ret == NULL)
    return scm_from_int (3);

  /* Deferred frees of ncurses structures are run in this thread.  */
  gucu_set_curses_thread ();
  gucu_screen_created (ret);

  SCM s_ret = _scm_from_screen_and_ports (ret, c_inp, c_outp);

  return s_ret;
}


/* Create a window from the data that putwin wrote to PORT.  The data
   is binary, so PORT should be a binary port, such as a file port or
   a bytevector port.  */
SCM
gucu_getwin (SCM port)
{
  FILE *fp;
  WINDOW *c_win;
#ifndef GUCU_USE_COOKIE
  char buf[BUFSIZ];
  size_t n;
#endif

  SCM_ASSERT (scm_is_true (scm_input_port_p (port)), port, SCM_ARG1,
              "getwin");

#ifdef GUCU_USE_COOKIE
  {
    struct port_cookie cookie;

    port_cookie_init (&cookie, port);
    fp = fopencookie (&cookie, "rb", port_funcs);

    if (fp == NULL)
      return SCM_BOOL_F;

    c_win = getwin (fp);

    fclose (fp);

    if (cookie.failed)
      {
        if (c_win != NULL)
          delwin (c_win);
        port_cookie_rethrow (&cookie);
      }
  }
#else
  /* Copy all of the data in the port to a temporary file, for getwin
     to read.  */
  scm_dynwind_begin (0);

  fp = tmpfile ();
  if (fp == NULL)
    scm_syserror ("getwin");
  scm_dynwind_unwind_handler (close_file, fp, SCM_F_WIND_EXPLICITLY);

  while ((n = scm_c_read (port, buf, sizeof buf)) > 0)
    if (fwrite (buf, 1, n, fp) != n)
      scm_syserror ("getwin");
  if (fflush (fp) == EOF)
    scm_syserror ("getwin");
  rewind (fp);

  c_win = getwin (fp);

  scm_dynwind_end ();
#endif

  if (c_win == NULL)
    return SCM_BOOL_F;

  return _scm_from_new_window (c_win);
}


/* Write all of the data of window WIN to PORT.  The data is binary,
   so PORT should be a binary port, such as a file port or a
   bytevector port.  */
SCM
gucu_putwin (SCM win, SCM port)
{
  WINDOW *c_win;
  FILE *fp;
  int ret;
#ifndef GUCU_USE_COOKIE
  char buf[BUFSIZ];
  size_t n;
#endif

  SCM_ASSERT (_scm_is_window (win), win, SCM_ARG1, "putwin");
  SCM_ASSERT (scm_is_true (scm_output_port_p (port)), port, SCM_ARG2,
              "putwin");

  c_win = _scm_to_window (win);

#ifdef GUCU_USE_COOKIE
  {
    struct port_cookie cookie;

    /* The bytes go straight to PORT, through port_write.  */
    port_cookie_init (&cookie, port);
    fp = fopencookie (&cookie, "wb", port_funcs);

    if (fp == NULL)
      return SCM_BOOL_F;

    ret = putwin (c_win, fp);

    if (fclose (fp) == EOF)
      ret = ERR;

    port_cookie_rethrow (&cookie);
  }
#else
  /* putwin writes to a temporary file, which is then copied to
     PORT.  */
  scm_dynwind_begin (0);

  fp = tmpfile ();
  if (fp == NULL)
    scm_syserror ("putwin");
  scm_dynwind_unwind_handler (close_file, fp, SCM_F_WIND_EXPLICITLY);

  ret = putwin (c_win, fp);
  if (ret == OK)
    {
      rewind (fp);
      while ((n = fread (buf, 1, sizeof buf, fp)) > 0)
        scm_c_write (port, buf, n);
      if (ferror (fp))
        ret = ERR;
    }

  scm_dynwind_end ();
#endif

  if (ret == ERR)
    return SCM_BOOL_F;

  return SCM_BOOL_T;
}

void
gucu_init_port ()
{
  static int first = 1;

  if (first)
    {
#ifdef GUCU_USE_COOKIE
      port_funcs.read = port_read;
      port_funcs.write = port_write;
      port_funcs.seek = port_seek;
      port_funcs.close = port_close;
#endif
      scm_c_define_gsubr ("%newterm", 3, 0, 0, gucu_newterm);
      scm_c_define_gsubr ("getwin", 1, 0, 0, gucu_getwin);
      scm_c_define_gsubr ("putwin", 2, 0, 0, gucu_putwin);
      first = 0;
    }
}
