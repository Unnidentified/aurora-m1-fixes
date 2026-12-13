/*
 * aurora-dpms: minimal wlr-output-power-management client.
 *
 * Usage: aurora-dpms on|off|get [output-name]
 * With no output name, on/off apply to every output. Panel power
 * control only: no modeset, so windows do not resize or reflow.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>
#include "wlr-output-power-management-unstable-v1-client-protocol.h"

struct output_info {
	struct wl_output *output;
	char *name;
	uint32_t power_mode;
	int have_power_mode;
};

struct state {
	struct zwlr_output_power_manager_v1 *power_manager;
	struct output_info *outputs;
	size_t n_outputs, cap_outputs;
	const char *target;
	int want_mode; /* -1 get, 0 off, 1 on */
};

static void output_geometry(void *data, struct wl_output *output, int32_t x,
			    int32_t y, int32_t physical_width,
			    int32_t physical_height, int32_t subpixel,
			    const char *make, const char *model,
			    int32_t transform)
{
	(void)data; (void)output; (void)x; (void)y;
	(void)physical_width; (void)physical_height; (void)subpixel;
	(void)make; (void)model; (void)transform;
}

static void output_mode(void *data, struct wl_output *output, uint32_t flags,
			int32_t width, int32_t height, int32_t refresh)
{
	(void)data; (void)output; (void)flags;
	(void)width; (void)height; (void)refresh;
}

static void output_done(void *data, struct wl_output *output)
{
	(void)data; (void)output;
}

static void output_scale(void *data, struct wl_output *output, int32_t scale)
{
	(void)data; (void)output; (void)scale;
}

static void output_name(void *data, struct wl_output *output, const char *name)
{
	struct state *st = data;
	for (size_t i = 0; i < st->n_outputs; i++) {
		if (st->outputs[i].output == output) {
			free(st->outputs[i].name);
			st->outputs[i].name = strdup(name);
		}
	}
}

static void output_description(void *data, struct wl_output *output,
			       const char *description)
{
	(void)data; (void)output; (void)description;
}

static const struct wl_output_listener output_listener = {
	.geometry = output_geometry,
	.mode = output_mode,
	.done = output_done,
	.scale = output_scale,
	.name = output_name,
	.description = output_description,
};

static void add_output(struct state *st, struct wl_output *output)
{
	if (st->n_outputs == st->cap_outputs) {
		st->cap_outputs = st->cap_outputs ? st->cap_outputs * 2 : 4;
		st->outputs = realloc(st->outputs, st->cap_outputs * sizeof(*st->outputs));
	}
	struct output_info *info = &st->outputs[st->n_outputs++];
	memset(info, 0, sizeof(*info));
	info->output = output;
	wl_output_add_listener(output, &output_listener, st);
}

static void registry_handler(void *data, struct wl_registry *registry,
			     uint32_t name, const char *iface, uint32_t version)
{
	struct state *st = data;
	if (strcmp(iface, wl_output_interface.name) == 0) {
		struct wl_output *output = wl_registry_bind(
			registry, name, &wl_output_interface,
			version < 4 ? version : 4);
		add_output(st, output);
	} else if (strcmp(iface, zwlr_output_power_manager_v1_interface.name) == 0) {
		st->power_manager = wl_registry_bind(
			registry, name,
			&zwlr_output_power_manager_v1_interface, 1);
	}
}

static void registry_remove(void *data, struct wl_registry *registry,
			    uint32_t name)
{
	(void)data; (void)registry; (void)name;
}

static const struct wl_registry_listener registry_listener = {
	.global = registry_handler,
	.global_remove = registry_remove,
};

struct power_ctx {
	struct output_info *info;
};

static void mode_event(void *data, struct zwlr_output_power_v1 *power,
		       uint32_t mode)
{
	struct power_ctx *ctx = data;
	(void)power;
	ctx->info->power_mode = mode;
	ctx->info->have_power_mode = 1;
}

static const struct zwlr_output_power_v1_listener power_listener = {
	.mode = mode_event,
};

int main(int argc, char **argv)
{
	if (argc < 2 || (strcmp(argv[1], "on") && strcmp(argv[1], "off") &&
			 strcmp(argv[1], "get"))) {
		fprintf(stderr, "Usage: %s on|off|get [output-name]\n", argv[0]);
		return 2;
	}

	struct wl_display *display = wl_display_connect(NULL);
	if (!display) {
		fprintf(stderr, "aurora-dpms: cannot connect to Wayland display\n");
		return 1;
	}

	struct state st = {0};
	if (strcmp(argv[1], "get") == 0)
		st.want_mode = -1;
	else if (strcmp(argv[1], "on") == 0)
		st.want_mode = ZWLR_OUTPUT_POWER_V1_MODE_ON;
	else
		st.want_mode = ZWLR_OUTPUT_POWER_V1_MODE_OFF;
	st.target = argc > 2 ? argv[2] : NULL;

	struct wl_registry *registry = wl_display_get_registry(display);
	wl_registry_add_listener(registry, &registry_listener, &st);
	wl_display_roundtrip(display);
	wl_display_roundtrip(display); /* wl_output name events */

	if (!st.power_manager) {
		fprintf(stderr, "aurora-dpms: zwlr_output_power_manager_v1 unavailable\n");
		return 1;
	}

	int acted = 0;
	for (size_t i = 0; i < st.n_outputs; i++) {
		struct output_info *info = &st.outputs[i];
		if (st.target && (!info->name || strcmp(info->name, st.target) != 0))
			continue;
		struct power_ctx ctx = {.info = info};
		struct zwlr_output_power_v1 *power =
			zwlr_output_power_manager_v1_get_output_power(st.power_manager,
								      info->output);
		zwlr_output_power_v1_add_listener(power, &power_listener, &ctx);
		wl_display_roundtrip(display);
		if (st.want_mode >= 0) {
			zwlr_output_power_v1_set_mode(power, st.want_mode);
			acted++;
		} else {
			printf("%s power=%s\n",
			       info->name ? info->name : "(unknown)",
			       info->have_power_mode
				       ? (info->power_mode ? "on" : "off")
				       : "unknown");
			acted++;
		}
		zwlr_output_power_v1_destroy(power);
	}
	wl_display_roundtrip(display);

	if (!acted) {
		fprintf(stderr, "aurora-dpms: no matching output\n");
		return 1;
	}
	return 0;
}
