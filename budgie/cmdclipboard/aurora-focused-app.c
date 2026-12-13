/*
 * aurora-focused-app: print the app_id of the currently activated
 * toplevel via wlr-foreign-toplevel-management. Exits after the
 * initial state burst from the compositor.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>
#include "wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"

struct toplevel_info {
	struct zwlr_foreign_toplevel_handle_v1 *handle;
	char *app_id;
	int activated;
};

struct state {
	struct zwlr_foreign_toplevel_manager_v1 *manager;
	struct toplevel_info *tops;
	size_t n_tops, cap_tops;
};

static struct toplevel_info *find_top(struct state *st,
				      struct zwlr_foreign_toplevel_handle_v1 *h)
{
	for (size_t i = 0; i < st->n_tops; i++)
		if (st->tops[i].handle == h)
			return &st->tops[i];
	if (st->n_tops == st->cap_tops) {
		st->cap_tops = st->cap_tops ? st->cap_tops * 2 : 8;
		st->tops = realloc(st->tops, st->cap_tops * sizeof(*st->tops));
	}
	struct toplevel_info *info = &st->tops[st->n_tops++];
	memset(info, 0, sizeof(*info));
	info->handle = h;
	return info;
}

static void top_title(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
		      const char *title)
{
	(void)d; (void)h; (void)title;
}

static void top_app_id(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
		       const char *app_id)
{
	struct state *st = d;
	struct toplevel_info *info = find_top(st, h);
	free(info->app_id);
	info->app_id = strdup(app_id);
}

static void top_done(void *d, struct zwlr_foreign_toplevel_handle_v1 *h)
{
	(void)d; (void)h;
}

static void top_state(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
		      struct wl_array *state)
{
	struct state *st = d;
	struct toplevel_info *info = find_top(st, h);
	info->activated = 0;
	uint32_t *values = state->data;
	for (size_t i = 0; i < state->size / sizeof(uint32_t); i++) {
		if (values[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED)
			info->activated = 1;
	}
}

static void top_closed(void *d, struct zwlr_foreign_toplevel_handle_v1 *h)
{
	(void)d; (void)h;
}

static void top_output_enter(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
			     struct wl_output *o)
{
	(void)d; (void)h; (void)o;
}

static void top_output_leave(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
			     struct wl_output *o)
{
	(void)d; (void)h; (void)o;
}

static void top_parent(void *d, struct zwlr_foreign_toplevel_handle_v1 *h,
		       struct zwlr_foreign_toplevel_handle_v1 *p)
{
	(void)d; (void)h; (void)p;
}

static const struct zwlr_foreign_toplevel_handle_v1_listener top_listener = {
	.title = top_title,
	.app_id = top_app_id,
	.done = top_done,
	.state = top_state,
	.closed = top_closed,
	.output_enter = top_output_enter,
	.output_leave = top_output_leave,
	.parent = top_parent,
};

static void manager_toplevel(void *d,
			     struct zwlr_foreign_toplevel_manager_v1 *m,
			     struct zwlr_foreign_toplevel_handle_v1 *h)
{
	struct state *st = d;
	(void)m;
	find_top(st, h);
	zwlr_foreign_toplevel_handle_v1_add_listener(h, &top_listener, st);
}

static void manager_finished(void *d,
			     struct zwlr_foreign_toplevel_manager_v1 *m)
{
	(void)d; (void)m;
}

static const struct zwlr_foreign_toplevel_manager_v1_listener manager_listener = {
	.toplevel = manager_toplevel,
	.finished = manager_finished,
};

static void registry_handler(void *d, struct wl_registry *reg, uint32_t name,
			     const char *iface, uint32_t version)
{
	struct state *st = d;
	if (strcmp(iface, zwlr_foreign_toplevel_manager_v1_interface.name) == 0) {
		uint32_t want = version < 3 ? version : 3;
		st->manager = wl_registry_bind(
			reg, name, &zwlr_foreign_toplevel_manager_v1_interface, want);
	}
}

static void registry_remove(void *d, struct wl_registry *r, uint32_t n)
{
	(void)d; (void)r; (void)n;
}

static const struct wl_registry_listener registry_listener = {
	.global = registry_handler,
	.global_remove = registry_remove,
};

int main(void)
{
	struct wl_display *display = wl_display_connect(NULL);
	if (!display) {
		fprintf(stderr, "aurora-focused-app: cannot connect\n");
		return 1;
	}
	struct state st = {0};
	struct wl_registry *reg = wl_display_get_registry(display);
	wl_registry_add_listener(reg, &registry_listener, &st);
	wl_display_roundtrip(display);
	if (!st.manager) {
		fprintf(stderr, "aurora-focused-app: foreign toplevel unavailable\n");
		return 1;
	}
	zwlr_foreign_toplevel_manager_v1_add_listener(st.manager, &manager_listener, &st);
	wl_display_roundtrip(display);
	wl_display_roundtrip(display);

	for (size_t i = 0; i < st.n_tops; i++) {
		if (st.tops[i].activated && st.tops[i].app_id) {
			puts(st.tops[i].app_id);
			return 0;
		}
	}
	fprintf(stderr, "aurora-focused-app: no activated toplevel\n");
	return 1;
}
