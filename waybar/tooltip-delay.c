/*
 * LD_PRELOAD shim that shortens GTK3's hardcoded 500 ms tooltip hover delay.
 *
 * GTK 3.10+ ignores the gtk-tooltip-timeout setting; gtktooltip.c schedules
 * the popup with gdk_threads_add_timeout_full(0, 500, ..., display,
 * g_object_unref). We intercept that exact call shape and swap the interval.
 *
 * Build: gcc -shared -fPIC -O2 -o tooltip-delay.so tooltip-delay.c \
 *            $(pkg-config --cflags --libs gdk-3.0) -ldl
 * Delay is read from WAYBAR_TOOLTIP_DELAY (ms), default 100.
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <gdk/gdk.h>

#define GTK_HOVER_TIMEOUT 500

typedef guint (*add_timeout_fn)(gint, guint, GSourceFunc, gpointer, GDestroyNotify);

guint
gdk_threads_add_timeout_full (gint priority, guint interval, GSourceFunc function,
                              gpointer data, GDestroyNotify notify)
{
  static add_timeout_fn real;
  static guint delay = G_MAXUINT;

  if (!real)
    real = (add_timeout_fn) dlsym (RTLD_NEXT, "gdk_threads_add_timeout_full");

  if (delay == G_MAXUINT)
    {
      const char *env = getenv ("WAYBAR_TOOLTIP_DELAY");
      delay = env ? (guint) atoi (env) : 100;
    }

  if (interval == GTK_HOVER_TIMEOUT && priority == G_PRIORITY_DEFAULT &&
      notify == (GDestroyNotify) g_object_unref && GDK_IS_DISPLAY (data))
    interval = delay;

  return real (priority, interval, function, data, notify);
}
