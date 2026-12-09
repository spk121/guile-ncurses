/*
  menu_type.c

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
#include <menu.h>
#elif HAVE_NCURSES_CURSES_H
#include <ncurses/menu.h>
#elif HAVE_NCURSESW_CURSES_H
#include <ncursesw/menu.h>
#else
#error "No menu.h file included"
#endif

#include "menu_type.h"
#include "type.h"

SCM menu_fo_type;
SCM item_fo_type;

void gc_free_item (SCM x);
void gc_free_menu (SCM x);

typedef struct item_owner
{
  ITEM *item;
  int refcount;
  char *name;
  char *description;
  struct item_owner *next;
} item_owner;

static item_owner *item_owners;

static item_owner *
item_owner_find (ITEM *item)
{
  item_owner *owner;
  for (owner = item_owners; owner != NULL; owner = owner->next)
    {
      if (owner->item == item)
        return owner;
    }

  return NULL;
}

static void
item_owner_unregister (ITEM *item)
{
  item_owner **pp;

  for (pp = &item_owners; *pp != NULL; pp = &(*pp)->next)
    {
      if ((*pp)->item == item)
        {
          item_owner *owner = *pp;
          *pp = owner->next;
          free (owner);
          return;
        }
    }
}

static void
item_free_underlying (ITEM *item)
{
  item_owner *owner = item_owner_find (item);

  if (owner != NULL)
    {
      free (owner->name);
      free (owner->description);
      item_owner_unregister (item);
    }

  free_item (item);
}

/* Decrease the refcount of ITEM, and free it if it is no longer
   referenced.  This never throws, so that it can be used in deferred
   frees.  */
static void
item_release_quietly (ITEM *item)
{
  if (item_decrease_refcount (item) && item_get_refcount (item) == 0)
    item_free_underlying (item);
}

static void
item_free_deferred (void *item, void *unused1, void *unused2)
{
  (void) unused1;
  (void) unused2;
  item_release_quietly ((ITEM *) item);
}

/* item -- in C, an ITEM *.  In Scheme, a foreign object that contains the
 * pointer */

void
item_init_refcount (ITEM *item)
{
  item_owner *owner = item_owner_find (item);

  if (owner != NULL)
    {
      owner->refcount = 1;
      return;
    }

  owner = scm_malloc (sizeof (*owner));
  owner->item = item;
  owner->refcount = 1;
  owner->name = NULL;
  owner->description = NULL;
  owner->next = item_owners;
  item_owners = owner;
}

bool
item_increase_refcount (ITEM *item)
{
  item_owner *owner = item_owner_find (item);

  if (owner == NULL)
    return FALSE;

  if (owner->refcount >= INT_MAX)
    return FALSE;

  owner->refcount++;
  return TRUE;
}

bool
item_decrease_refcount (ITEM *item)
{
  item_owner *owner = item_owner_find (item);

  if (owner == NULL || owner->refcount == 0)
    return FALSE;

  owner->refcount--;
  return TRUE;
}

int
item_get_refcount (ITEM *item)
{
  item_owner *owner = item_owner_find (item);

  if (owner == NULL)
    return 0;

  return owner->refcount;
}

SCM
gucu_new_item (SCM name, SCM description)
{
  SCM_ASSERT (scm_is_string (name), name, SCM_ARG1, "new-item");
  SCM_ASSERT (scm_is_string (description), description, SCM_ARG2, "new-item");

  char *c_name = scm_to_locale_string (name);
  char *c_description = scm_to_locale_string (description);

  ITEM *c_item = new_item (c_name, c_description);
  if (c_item == NULL)
    {
      free (c_name);
      free (c_description);

      if (errno == E_BAD_ARGUMENT)
        {
          scm_error_scm (scm_from_locale_symbol ("ncurses"),
                         scm_from_locale_string ("new-item"),
                         scm_from_locale_string ("bad argument"),
                         SCM_BOOL_F, SCM_BOOL_F);
        }
      else if (errno == E_SYSTEM_ERROR)
        {
          scm_error_scm (scm_from_locale_symbol ("ncurses"),
                         scm_from_locale_string ("new-item"),
                         scm_from_locale_string ("system error"),
                         SCM_BOOL_F, SCM_BOOL_F);
        }
      else
        abort ();
    }

  /* This is a new item, so its refcount should be one. */
  item_init_refcount (c_item);

  item_owner *owner = item_owner_find (c_item);
  if (owner == NULL)
    {
      free (c_name);
      free (c_description);
      free_item (c_item);
      scm_misc_error ("new-item", "internal tracking failure", SCM_EOL);
    }
  owner->name = c_name;
  owner->description = c_description;

  SCM ret = _scm_from_item (c_item);

  return ret;
}


int
_scm_is_item (SCM x)
{
  if (SCM_IS_A_P (x, item_fo_type))
    {
      if (scm_foreign_object_ref (x, 0) == NULL)
        return 0;
      else
        return 1;
    }
  else
    return 0;
}

ITEM *
_scm_to_item (SCM x)
{
  return (ITEM *) scm_foreign_object_ref (x, 0);
}

SCM
_scm_from_item (ITEM *x)
{
  SCM s_item;

  assert (x != NULL);

  s_item = scm_make_foreign_object_1 (item_fo_type, x);

  assert (x == (ITEM *) scm_foreign_object_ref (s_item, 0));

  if (0)
    {
      fprintf (stderr, "Making <#item> foreign object from ITEM * %p\n",
               (void *) x);
    }

  return (s_item);
}

/* The GC free function for items.  It runs as a finalizer, so it only
   detaches the item, and the item is released later in the curses
   thread.  */
void
gc_free_item (SCM item)
{
  ITEM *m = _scm_to_item (item);
  if (m != NULL)
    {
      scm_foreign_object_set_x (item, 0, NULL);
      gucu_defer_free (item_free_deferred, m, NULL, NULL);
    }
}

SCM
gucu_is_item_p (SCM x)
{
  return scm_from_bool (_scm_is_item (x));
}

SCM
gucu_item_equal_p (SCM item1, SCM item2)
{
  scm_assert_foreign_object_type (item_fo_type, item1);
  scm_assert_foreign_object_type (item_fo_type, item2);
  return scm_from_bool (_scm_to_item (item1) == _scm_to_item (item2));
}

SCM
gucu_item_refcount (SCM x)
{
  SCM_ASSERT (_scm_is_item (x), x, SCM_ARG1, "%item-refcount");

  ITEM *m = _scm_to_item (x);
  return scm_from_int (item_get_refcount (m));
}

// menu -- in C, a MENU *.  In Scheme, a foreign object that contains
// the pointer to a form along with a list that contains the SCM of
// the fields

// Note the C Menu item's internal list of fields must match the SCM
// list of field to avoid garbage collection madness.

int
_scm_is_menu (SCM x)
{
  if (SCM_IS_A_P (x, menu_fo_type))
    {
      if (scm_foreign_object_ref (x, 0) == NULL)
        return 0;
      else
        return 1;
    }
  else
    return 0;
}

MENU *
_scm_to_menu (SCM x)
{
  scm_assert_foreign_object_type (menu_fo_type, x);
  return (MENU *) scm_foreign_object_ref (x, 0);
}

SCM
gucu_menu_equal_p (SCM menu1, SCM menu2)
{
  return scm_from_bool (_scm_to_menu (menu1) == _scm_to_menu (menu2));
}

// There is no _scm_from_menu since we need its items as a list to do
// that
// SCM _scm_from_menu (MENU *x)

/* Free MENU, which is a user of the windows with the owner records WIN
   and SUB, and release its items and windows.  If the menu can't be
   freed, it is leaked.  This never throws, so that it can be used in
   deferred frees.  */
static void
menu_free_deferred (void *vmenu, void *win, void *sub)
{
  MENU *menu = vmenu;
  int retval;
  int i;

  // The item array is the one allocated in gucu_new_menu.
  // free_menu disconnects the items from the menu but frees
  // neither the items nor the array, so hold on to it here.
  int len = item_count (menu);
  ITEM **pitems = menu_items (menu);

  if (len < 0 || pitems == NULL)
    len = 0;

  // A menu that is freed without having been unposted is unposted
  // here.  The windows are still valid, because the menu is one of
  // their users, unless delscreen has freed them.  Then, unposting the
  // menu would touch the freed windows, so the menu and its items are
  // leaked instead.
  retval = free_menu (menu);
  if (retval == E_POSTED && (window_freed (win) || window_freed (sub)))
    {
      window_release (win);
      window_release (sub);
      return;
    }
  if (retval == E_POSTED)
    {
      unpost_menu (menu);
      retval = free_menu (menu);
    }
  if (retval != E_OK)
    return;

  // Decrease the refcount on these items, and maybe free them.
  for (i = 0; i < len; i++)
    item_release_quietly (pitems[i]);

  // Free the item array allocated in gucu_new_menu.
  free (pitems);

  window_release ((window_owner *) win);
  window_release ((window_owner *) sub);
}

/* The GC free function for menus.  The name is gc_free_menu because
   the curses primitive that frees memory is called free_menu.  It runs
   as a finalizer, so it only detaches the menu, and the menu is freed
   later in the curses thread.  */
void
gc_free_menu (SCM x)
{
  MENU *menu = (MENU *) scm_foreign_object_ref (x, 0);
  if (menu != NULL)
    {
      window_owner *win = scm_foreign_object_ref (x, 3);
      window_owner *sub = scm_foreign_object_ref (x, 4);

      scm_foreign_object_set_x (x, 0, NULL);
      scm_foreign_object_set_x (x, 3, NULL);
      scm_foreign_object_set_x (x, 4, NULL);
      gucu_defer_free (menu_free_deferred, menu, win, sub);
    }

  /* Release the references holding the window and subwindow. */
  scm_foreign_object_set_x (x, 1, SCM_UNPACK_POINTER (SCM_BOOL_F));
  scm_foreign_object_set_x (x, 2, SCM_UNPACK_POINTER (SCM_BOOL_F));
}

SCM
gucu_is_menu_p (SCM x)
{
  return scm_from_bool (_scm_is_menu (x));
}

SCM
gucu_new_menu (SCM items)
{
  size_t len;
  ITEM **c_items;
  SCM fobj;
  SCM entry;
  size_t i;

  /* Step 0: Check input list */
  SCM_ASSERT (scm_is_true (scm_list_p (items)), items, SCM_ARG1, "new-menu");

  len = scm_to_size_t (scm_length (items));
  if (len == 0)
    {
      scm_wrong_type_arg ("new-menu", SCM_ARG1, items);
      return (SCM_UNSPECIFIED);
    }
  for (i = 0; i < len; i++)
    {
      entry = scm_list_ref (items, scm_from_int (i));
      if (!_scm_is_item (entry))
        scm_wrong_type_arg ("new-menu", SCM_ARG1, items);
    }
  for (i = 0; i < len; i++)
    {
      entry = scm_list_ref (items, scm_from_int (i));
      ITEM *it = _scm_to_item (entry);
      if (item_index (it) != ERR)
        scm_error_scm (scm_from_locale_symbol ("ncurses"),
                       scm_from_locale_string ("new-menu"),
                       scm_from_locale_string
                       ("~A is already assigned to a menu"),
                       scm_list_1 (entry), SCM_BOOL_F);
    }

  // Step 1: create the foreign object.  This is done before
  // allocating the item array, so that the array isn't leaked if this
  // throws.
  {
    void *vals[5] = { NULL, SCM_UNPACK_POINTER (SCM_BOOL_F),
      SCM_UNPACK_POINTER (SCM_BOOL_F), NULL, NULL
    };
    fobj = scm_make_foreign_object_n (menu_fo_type, 5, vals);
  }

  // Step 2: allocate memory.  scm_malloc throws if memory is
  // exhausted.
  c_items = scm_malloc (sizeof (ITEM *) * (len + 1));

  // Step 3: initialize it
  for (i = 0; i < len; i++)
    {
      entry = scm_list_ref (items, scm_from_int (i));
      c_items[i] = _scm_to_item (entry);
      if (!item_increase_refcount (c_items[i]))
        {
          size_t j;
          for (j = 0; j < i; j++)
            item_decrease_refcount (c_items[j]);

          free (c_items);

          scm_misc_error ("new-menu", "too many references on item ~s",
                          scm_list_1 (entry));
        }
    }

  /* This is a null-terminated array */
  c_items[len] = NULL;

  MENU *menu = new_menu (c_items);

  if (menu == NULL)
    {
      for (i = 0; i < len; i++)
        item_decrease_refcount (c_items[i]);

      free (c_items);
      if (errno == E_NOT_CONNECTED)
        {
          scm_misc_error ("new-menu", "menu has no items", SCM_EOL);
        }
      else if (errno == E_SYSTEM_ERROR)
        {
          scm_error_scm (scm_from_locale_symbol ("ncurses"),
                         scm_from_locale_string ("new-menu"),
                         scm_from_locale_string ("system error"),
                         SCM_BOOL_F, SCM_BOOL_F);
        }
      else
        abort ();
    }
  scm_foreign_object_set_x (fobj, 0, menu);

  return fobj;
}

#define makeFO(a,b,c) scm_make_foreign_object_type((a),(b),(c))
#define u8sym(x) scm_from_utf8_symbol(x)
void
gucu_menu_init_type ()
{
  /* Items and menus are freed through deferred frees.  */
  gucu_init_deferred_free ();

  item_fo_type = makeFO (u8sym ("item"),
                         scm_list_1 (u8sym ("data")), gc_free_item);
  scm_c_define_gsubr ("item?", 1, 0, 0, gucu_is_item_p);
  scm_c_define_gsubr ("item=?", 2, 0, 0, gucu_item_equal_p);
  scm_c_define_gsubr ("new-item", 2, 0, 0, gucu_new_item);
  scm_c_define_gsubr ("%item-refcount", 1, 0, 0, gucu_item_refcount);

  /* The menu foreign object has 5 slots.
     1. The ncurses MENU * structure, or NULL if the menu has been
     freed.
     2. The <window> set by set-menu-win!, or #f.
     3. The <window> set by set-menu-sub!, or #f.
     4. The owner record of the window that the menu is a user of as
     its window, or NULL.
     5. The owner record of the window that the menu is a user of as
     its subwindow, or NULL.
     Slots 4 and 5 are kept apart from slots 2 and 3 because, when the
     menu is garbage collected, the <window> objects may already have
     been finalized.  */
  menu_fo_type = makeFO (u8sym ("menu"),
                         scm_list_5 (u8sym ("menu"), u8sym ("window"),
                                     u8sym ("subwindow"),
                                     u8sym ("window-ptr"),
                                     u8sym ("subwindow-ptr")), gc_free_menu);
  scm_c_define_gsubr ("menu?", 1, 0, 0, gucu_is_menu_p);
  scm_c_define_gsubr ("menu=?", 2, 0, 0, gucu_menu_equal_p);
  scm_c_define_gsubr ("new-menu", 1, 0, 0, gucu_new_menu);
}
