/*
  form_type.c

  Copyright 2009, 2010, 2011, 2014, 2016, 2019, 2026 Free Software Foundation, Inc.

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

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <libguile.h>
#include <stdio.h>
#include <string.h>

#if HAVE_CURSES_H
#include <curses.h>
#include <form.h>
#elif HAVE_NCURSES_CURSES_H
#include <ncurses/curses.h>
#include <ncurses/form.h>
#elif HAVE_NCURSESW_CURSES_H
#include <ncursesw/curses.h>
#include <ncursesw/form.h>
#else
#error "No curses.h file included"
#endif

#include "form_func.h"
#include "form_type.h"
#include "gucuconfig.h"
#include "type.h"

SCM form_fo_type;
SCM field_fo_type;

typedef struct field_owner
{
  FIELD *field;
  int refcount;
  /* The serial number of the screen that was current when the field
     was made.  The field's working window is on that screen.  */
  unsigned long screen;
  struct field_owner *next;
} field_owner;

static field_owner *field_owners;

static field_owner *
field_owner_find (FIELD *field)
{
  field_owner *owner;
  for (owner = field_owners; owner != NULL; owner = owner->next)
    {
      if (owner->field == field)
        return owner;
    }

  return NULL;
}

static void
field_owner_unregister (FIELD *field)
{
  field_owner **pp;

  for (pp = &field_owners; *pp != NULL; pp = &(*pp)->next)
    {
      if ((*pp)->field == field)
        {
          field_owner *owner = *pp;
          *pp = owner->next;
          free (owner);
          return;
        }
    }
}

static void
field_free_underlying (FIELD *field)
{
  field_owner *owner = field_owner_find (field);
  int screen_live = (owner == NULL
                     || gucu_screen_serial_live (owner->screen));

  field_owner_unregister (field);
  /* free_field deletes the field's working window.  If delscreen has
     already freed it with the rest of its screen, the field is leaked
     instead.  */
  if (screen_live)
    free_field (field);
}

static void
field_release_and_maybe_free (FIELD *field)
{
  if (!field_decrease_refcount (field))
    {
      scm_misc_error ("garbage collection of field",
                      "refcount underflow", SCM_EOL);
    }

  if (field_get_refcount (field) == 0)
    field_free_underlying (field);
}

/* Like field_release_and_maybe_free, but never throws, for use in
   deferred frees.  */
static void
field_release_quietly (FIELD *field)
{
  if (field_decrease_refcount (field) && field_get_refcount (field) == 0)
    field_free_underlying (field);
}

static void
field_free_deferred (void *field, void *unused1, void *unused2)
{
  (void) unused1;
  (void) unused2;
  field_release_quietly ((FIELD *) field);
}

// field -- in C, a FIELD.  In Scheme, a foreign object that contains
// the pointer

void
field_init_refcount (FIELD *field)
{
  field_owner *owner = field_owner_find (field);

  if (owner != NULL)
    {
      owner->refcount = 1;
      owner->screen = gucu_current_screen_serial ();
      return;
    }

  owner = scm_malloc (sizeof (*owner));
  owner->field = field;
  owner->refcount = 1;
  owner->screen = gucu_current_screen_serial ();
  owner->next = field_owners;
  field_owners = owner;
}

bool
field_increase_refcount (FIELD *field)
{
  field_owner *owner = field_owner_find (field);

  if (owner == NULL)
    return FALSE;

  if (owner->refcount >= INT_MAX)
    return FALSE;

  owner->refcount++;
  return TRUE;
}

bool
field_decrease_refcount (FIELD *field)
{
  field_owner *owner = field_owner_find (field);

  if (owner == NULL || owner->refcount == 0)
    return FALSE;

  owner->refcount--;
  return TRUE;
}

int
field_get_refcount (FIELD *field)
{
  field_owner *owner = field_owner_find (field);

  if (owner == NULL)
    return 0;

  return owner->refcount;
}


int
_scm_is_field (SCM x)
{
  if (SCM_IS_A_P (x, field_fo_type))
    {
      if (scm_foreign_object_ref (x, 0) != NULL)
        return 1;
      else
        return 0;
    }
  else
    return 0;
}

FIELD *
_scm_to_field (SCM x)
{
  return (FIELD *) scm_foreign_object_ref (x, 0);
}

SCM
_scm_from_field (FIELD *x)
{
  SCM s_field;

  assert (x != NULL);

  s_field = scm_make_foreign_object_1 (field_fo_type, x);

  assert (x == (FIELD *) scm_foreign_object_ref (s_field, 0));

  if (0)
    {
      fprintf (stderr, "Making <#field> foreign object from FIELD * %p\n",
               (void *) x);
    }

  return (s_field);
}

SCM
gucu_new_field (SCM height, SCM width, SCM top, SCM left, SCM offscreen,
                SCM nbuffers)
{
  SCM_ASSERT (scm_is_integer (height), height, SCM_ARG1, "new-field");
  SCM_ASSERT (scm_is_integer (width), width, SCM_ARG2, "new-field");
  SCM_ASSERT (scm_is_integer (top), top, SCM_ARG3, "new-field");
  SCM_ASSERT (scm_is_integer (left), left, SCM_ARG4, "new-field");
  SCM_ASSERT (scm_is_integer (offscreen), offscreen, SCM_ARG5, "new-field");
  SCM_ASSERT (scm_is_integer (nbuffers), nbuffers, SCM_ARG6, "new-field");

  int c_height = scm_to_int (height);
  int c_width = scm_to_int (width);
  int c_top = scm_to_int (top);
  int c_left = scm_to_int (left);
  int c_offscreen = scm_to_int (offscreen);
  int c_nbuffers = scm_to_int (nbuffers);

  FIELD *f =
    new_field (c_height, c_width, c_top, c_left, c_offscreen, c_nbuffers);
  if (f == NULL)
    {
      if (errno == E_BAD_ARGUMENT)
        {
          scm_misc_error ("new-field", "bad argument", SCM_EOL);
        }
      else if (errno == E_SYSTEM_ERROR)
        {
          scm_misc_error ("new-field", "system error", SCM_EOL);
        }
      else
        abort ();
    }

  /* This is a new field, so its refcount should be one. */
  field_init_refcount (f);

  SCM ret = _scm_from_field (f);

  return ret;
}


/* The GC free function for fields.  It runs as a finalizer, so it
   only detaches the field, and the field is released later in the
   curses thread.  */
void
gc_free_field (SCM field)
{
  FIELD *f = _scm_to_field (field);

  if (f != NULL)
    {
      /* Detach the field's data from the field.  */
      scm_foreign_object_set_x (field, 0, NULL);
      gucu_defer_free (field_free_deferred, f, NULL, NULL);
    }
}

/* Release a field on request.  The FIELD * is freed once no form
   uses it.  */
void
_scm_free_field (SCM field)
{
  FIELD *f = _scm_to_field (field);

  if (f != NULL)
    {
      field_release_and_maybe_free (f);
      /* Detach the field's data from the field.  */
      scm_foreign_object_set_x (field, 0, NULL);
    }
}

SCM
gucu_is_field_p (SCM x)
{
  return scm_from_bool (_scm_is_field (x));
}

SCM
gucu_field_refcount (SCM x)
{
  SCM_ASSERT (_scm_is_field (x), x, SCM_ARG1, "%field-refcount");

  FIELD *m = _scm_to_field (x);
  return scm_from_int (field_get_refcount (m));
}

int
_scm_is_list_of_fields (SCM fields)
{
  int i, len;

  if (!scm_is_true (scm_list_p (fields)))
    return 0;
  len = scm_to_size_t (scm_length (fields));
  if (len == 0)
    return 0;
  for (i = 0; i < len; i++)
    {
      SCM entry;
      entry = scm_list_ref (fields, scm_from_int (i));
      if (!_scm_is_field (entry))
        return 0;
    }
  return 1;
}

int
_scm_is_list_of_unattached_fields (SCM fields)
{
  int i, len;

  if (!scm_is_true (scm_list_p (fields)))
    return 0;
  len = scm_to_size_t (scm_length (fields));
  if (len == 0)
    return 0;
  for (i = 0; i < len; i++)
    {
      SCM entry;
      entry = scm_list_ref (fields, scm_from_int (i));
      if (!_scm_is_field (entry))
        return 0;
      if (field_index (_scm_to_field (entry)) != ERR)
        return 0;
    }
  return 1;
}

// form -- in C, a FORM *.  In Scheme, a foreign object that contains
// the pointer to a form along with a list that contains the SCM of
// the fields

// N.B.: form->field must point to a C array containing the FIELD *
// contained in the SCM fields.

/* A form that has been freed with free-form keeps its type but has a
   NULL FORM *.  It is not treated as a form, because ncurses would
   apply any operation on a NULL FORM * to its global default form.  */
int
_scm_is_form (SCM x)
{
  if (SCM_IS_A_P (x, form_fo_type))
    {
      if (scm_foreign_object_ref (x, 0) != NULL)
        return 1;
      else
        return 0;
    }
  else
    return 0;
}

FORM *
_scm_to_form (SCM x)
{
  scm_assert_foreign_object_type (form_fo_type, x);
  return (FORM *) scm_foreign_object_ref (x, 0);
}

/* Free FORM, which is a user of the windows with the owner records
   WIN and SUB, and release its fields and windows.  Return the ncurses
   error code.  If the form can't be freed, nothing is changed.  This
   never throws, so that it can be used in deferred frees.  */
static int
form_free_now (FORM *form, window_owner *win, window_owner *sub)
{
  /* The field array is the one allocated in gucu_new_form or
     gucu_set_form_fields_x.  free_form disconnects the fields from the
     form but frees neither the fields nor the array, so hold on to it
     here.  */
  int len = field_count (form);
  FIELD **pfields = form_fields (form);
  int retval;

  if (len < 0 || pfields == NULL)
    len = 0;

  /* A form that is freed without having been unposted is unposted
     here.  The windows are still valid, because the form is one of
     their users, unless delscreen has freed them.  Then, unposting the
     form would touch the freed windows, so the form and its fields are
     leaked instead.  */
  retval = free_form (form);
  if (retval == E_POSTED && (window_freed (win) || window_freed (sub)))
    {
      window_release (win);
      window_release (sub);
      return E_OK;
    }
  if (retval == E_POSTED)
    {
      unpost_form (form);
      retval = free_form (form);
    }
  if (retval != E_OK)
    return retval;

  /* Decrease the refcount and maybe free the fields.  */
  for (int i = 0; i < len; i++)
    field_release_quietly (pfields[i]);
  free (pfields);

  window_release (win);
  window_release (sub);
  return E_OK;
}

static void
form_free_deferred (void *form, void *win, void *sub)
{
  /* If the form can't be freed, it is leaked.  */
  form_free_now ((FORM *) form, (window_owner *) win, (window_owner *) sub);
}

/* Detach the form and its windows from the foreign object X.  */
static void
form_detach (SCM x)
{
  scm_foreign_object_set_x (x, 0, NULL);
  scm_foreign_object_set_x (x, 1, SCM_UNPACK_POINTER (SCM_BOOL_F));
  scm_foreign_object_set_x (x, 2, SCM_UNPACK_POINTER (SCM_BOOL_F));
  scm_foreign_object_set_x (x, 3, NULL);
  scm_foreign_object_set_x (x, 4, NULL);
}

/* The GC free function for forms.  It runs as a finalizer, so it only
   detaches the form, and the form is freed later in the curses
   thread.  */
void
gc_free_form (SCM x)
{
  FORM *form = (FORM *) scm_foreign_object_ref (x, 0);

  if (form != NULL)
    {
      window_owner *win = scm_foreign_object_ref (x, 3);
      window_owner *sub = scm_foreign_object_ref (x, 4);

      form_detach (x);
      gucu_defer_free (form_free_deferred, form, win, sub);
    }
}

/* Free a form on request.  */
void
_scm_free_form (SCM x)
{
  FORM *form = (FORM *) scm_foreign_object_ref (x, 0);

  if (form != NULL)
    {
      int retval = form_free_now (form, scm_foreign_object_ref (x, 3),
                                  scm_foreign_object_ref (x, 4));

      if (retval == E_BAD_ARGUMENT)
        scm_error_scm (scm_from_locale_symbol ("ncurses"),
                       scm_from_locale_string ("free-form"),
                       scm_from_locale_string ("bad argument"), SCM_BOOL_F,
                       SCM_BOOL_F);
      else if (retval == E_POSTED)
        scm_error_scm (scm_from_locale_symbol ("ncurses"),
                       scm_from_locale_string ("free-form"),
                       scm_from_locale_string ("posted"), SCM_BOOL_F,
                       SCM_BOOL_F);

      form_detach (x);
    }
}

SCM
gucu_is_form_p (SCM x)
{
  return scm_from_bool (_scm_is_form (x));
}

SCM
gucu_new_form (SCM fields)
{
  size_t len;
  FIELD **c_fields;
  SCM fobj;
  SCM entry;
  size_t i;

  // Step 0: check the inputs
  if (!_scm_is_list_of_fields (fields))
    scm_wrong_type_arg_msg ("new-form", SCM_ARG1, fields, "list of #<field>");
  if (!_scm_is_list_of_unattached_fields (fields))
    scm_misc_error ("new-form",
                    "fields may not be attached to more than one form: ~s",
                    scm_list_1 (fields));

  // Step 1: Create the foreign object.  This is done before
  // allocating the field array, so that the array isn't leaked if
  // this throws.
  {
    void *vals[5] = { NULL, SCM_UNPACK_POINTER (SCM_BOOL_F),
      SCM_UNPACK_POINTER (SCM_BOOL_F), NULL, NULL
    };
    fobj = scm_make_foreign_object_n (form_fo_type, 5, vals);
  }

  // Step 2: allocate memory.  scm_malloc throws if memory is
  // exhausted.
  len = scm_to_size_t (scm_length (fields));
  c_fields = scm_malloc (sizeof (FIELD *) * (len + 1));

  // Step 3: initialize it
  for (i = 0; i < len; i++)
    {
      entry = scm_list_ref (fields, scm_from_int (i));
      c_fields[i] = _scm_to_field (entry);
      if (!field_increase_refcount (c_fields[i]))
        {
          size_t j;
          for (j = 0; j < i; j++)
            field_decrease_refcount (c_fields[j]);

          free (c_fields);
          scm_misc_error ("new-form", "too many references on field ~s",
                          scm_list_1 (entry));
        }
    }
  c_fields[len] = (FIELD *) NULL;

  FORM *form = new_form (c_fields);

  if (form == NULL)
    {
      for (i = 0; i < len; i++)
        field_decrease_refcount (c_fields[i]);

      free (c_fields);
      if (errno == E_BAD_ARGUMENT)
        {
          scm_error_scm (scm_from_locale_symbol ("ncurses"),
                         scm_from_locale_string ("new-form"),
                         scm_from_locale_string ("bad argument"),
                         fields, SCM_BOOL_F);
        }
      else if (errno == E_CONNECTED)
        {
          scm_error_scm (scm_from_locale_symbol ("ncurses"),
                         scm_from_locale_string ("new-form"),
                         scm_from_locale_string ("connected"),
                         SCM_BOOL_F, SCM_BOOL_F);
        }
      else if (errno == E_SYSTEM_ERROR)
        {
          scm_error_scm (scm_from_locale_symbol ("ncurses"),
                         scm_from_locale_string ("new-form"),
                         scm_from_locale_string ("system error"),
                         SCM_BOOL_F, SCM_BOOL_F);
        }
      else
        abort ();
    }

  scm_foreign_object_set_x (fobj, 0, form);

  return fobj;
}

// Return the fields on which the form depends
SCM
gucu_form_fields (SCM form)
{
  int i;

  scm_assert_foreign_object_type (form_fo_type, form);

  FORM *c_form = (FORM *) scm_foreign_object_ref (form, 0);
  if (c_form == NULL)
    return SCM_EOL;
  else
    {
      int len = field_count (c_form);
      if (len == ERR || len == 0)
        return SCM_EOL;
      else
        {
          FIELD **pfields;
          pfields = form_fields (c_form);
          SCM list = SCM_EOL;
          if (pfields == NULL)
            return SCM_EOL;
          else
            {
              for (i = 0; i < len; i++)
                {
                  SCM entry;
                  field_increase_refcount (pfields[i]);
                  entry = _scm_from_field (pfields[i]);
                  list = scm_append (scm_list_2 (list, scm_list_1 (entry)));
                }
              return list;
            }
        }
    }
  return SCM_EOL;
}

// Detach the current fields from the form and replace them with
// a new list of fields.
SCM
gucu_set_form_fields_x (SCM form, SCM fields)
{
  SCM_ASSERT (_scm_is_form (form), form, SCM_ARG1, "set-form-fields!");

  FIELD **c_fields;
  SCM entry;
  size_t i;
  int ret;

  if (!_scm_is_list_of_fields (fields))
    scm_wrong_type_arg_msg ("set-form-field!", SCM_ARG2, fields,
                            "list of #<field>");

  /* FIXME: Check that all of the fields are either unattached or are attached to this
     form.  Is there a way to do that check?  */

  FORM *c_form = (FORM *) scm_foreign_object_ref (form, 0);
  if (c_form != NULL)
    {
      FIELD **pfield_prev = NULL;
      size_t len_prev;
      size_t len_cur;

      /* Hold on to the old fields list.  */
      {
        int field_count_prev = field_count (c_form);
        if (field_count_prev > 0)
          {
            len_prev = (size_t) field_count_prev;
            pfield_prev = form_fields (c_form);
          }
        else
          {
            len_prev = 0;
          }
      }

      /* Make a new fields list.  */
      len_cur = scm_to_size_t (scm_length (fields));
      c_fields = scm_malloc (sizeof (FIELD *) * (len_cur + 1));
      for (i = 0; i < len_cur; i++)
        {
          entry = scm_list_ref (fields, scm_from_int (i));
          c_fields[i] = _scm_to_field (entry);
          if (!field_increase_refcount (c_fields[i]))
            {
              size_t j;
              for (j = 0; j < i; j++)
                field_decrease_refcount (c_fields[j]);

              free (c_fields);
              scm_misc_error ("set-form-fields!",
                              "too many references on field ~s",
                              scm_list_1 (entry));
            }
        }
      c_fields[len_cur] = (FIELD *) NULL;

      /* Attach the new fields to the form.  */
      ret = set_form_fields (c_form, c_fields);
      if (ret == E_BAD_ARGUMENT)
        {
          for (i = 0; i < len_cur; i++)
            field_decrease_refcount (c_fields[i]);
          free (c_fields);
          scm_out_of_range ("set-form-fields!", fields);
        }
      else if (ret == E_CONNECTED)
        {
          for (i = 0; i < len_cur; i++)
            field_decrease_refcount (c_fields[i]);
          free (c_fields);
          form_connected_error ("set-form-fields!");
        }
      else if (ret == E_POSTED)
        {
          for (i = 0; i < len_cur; i++)
            field_decrease_refcount (c_fields[i]);
          free (c_fields);
          form_posted_error ("set-form-fields!");
        }
      else if (ret == E_SYSTEM_ERROR)
        {
          for (i = 0; i < len_cur; i++)
            field_decrease_refcount (c_fields[i]);
          free (c_fields);
          scm_syserror ("set-form-fields!");
        }

      /* Decrease the refcount on the old fields, and maybe free. */
      if (len_prev > 0 && pfield_prev != NULL)
        {
          for (i = 0; i < len_prev; i++)
            {
              field_release_and_maybe_free (pfield_prev[i]);
            }
          free (pfield_prev);
        }
    }

  return SCM_UNSPECIFIED;
}


#define makeFO(a,b,c) scm_make_foreign_object_type((a),(b),(c))
#define u8sym(x) scm_from_utf8_symbol(x)
void
gucu_form_init_type ()
{
  /* Fields and forms are freed through deferred frees.  */
  gucu_init_deferred_free ();

  field_fo_type = makeFO (u8sym ("field"),
                          scm_list_1 (u8sym ("field")), gc_free_field);
  scm_c_define_gsubr ("field?", 1, 0, 0, gucu_is_field_p);
  scm_c_define_gsubr ("%field-refcount", 1, 0, 0, gucu_field_refcount);

  /* The form foreign object has 5 slots.
     1. The ncurses FORM * structure, or NULL if the form has been
     freed.
     2. The <window> set by set-form-win!, or #f.
     3. The <window> set by set-form-sub!, or #f.
     4. The owner record of the window that the form is a user of as
     its window, or NULL.
     5. The owner record of the window that the form is a user of as
     its subwindow, or NULL.
     Slots 4 and 5 are kept apart from slots 2 and 3 because, when the
     form is garbage collected, the <window> objects may already have
     been finalized.  */
  form_fo_type = makeFO (u8sym ("form"),
                         scm_list_5 (u8sym ("form"),
                                     u8sym ("window"),
                                     u8sym ("subwindow"),
                                     u8sym ("window-ptr"),
                                     u8sym ("subwindow-ptr")), gc_free_form);
  scm_c_define_gsubr ("form?", 1, 0, 0, gucu_is_form_p);

  scm_c_define_gsubr ("new-field", 6, 0, 0, gucu_new_field);
  scm_c_define_gsubr ("new-form", 1, 0, 0, gucu_new_form);
  scm_c_define_gsubr ("form-fields", 1, 0, 0, gucu_form_fields);
  scm_c_define_gsubr ("set-form-fields!", 2, 0, 0, gucu_set_form_fields_x);
}
