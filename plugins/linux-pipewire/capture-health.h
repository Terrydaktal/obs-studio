/* SPDX-License-Identifier: GPL-2.0-or-later */

#pragma once

#include <stdbool.h>
#include <stdint.h>

enum obs_pipewire_capture_status {
	OBS_PIPEWIRE_CAPTURE_IDLE = 0,
	OBS_PIPEWIRE_CAPTURE_WAITING = 1,
	OBS_PIPEWIRE_CAPTURE_LIVE = 2,
	OBS_PIPEWIRE_CAPTURE_FAILED = 3,
};

/*
 * Zero-initialize for an idle, hidden capture. The caller must serialize all
 * access, including status reads, and ensure events belong to the current
 * attempt. All timestamps come from the same monotonic clock in microseconds.
 */
struct obs_pipewire_capture_health {
	enum obs_pipewire_capture_status state;
	bool visible;
	int64_t wait_started_us;
};

static inline void obs_pipewire_capture_health_reset(struct obs_pipewire_capture_health *health)
{
	health->state = OBS_PIPEWIRE_CAPTURE_IDLE;
	health->wait_started_us = 0;
}

static inline void obs_pipewire_capture_health_begin(struct obs_pipewire_capture_health *health, int64_t now_us)
{
	health->state = OBS_PIPEWIRE_CAPTURE_WAITING;
	health->wait_started_us = health->visible ? now_us : 0;
}

static inline void obs_pipewire_capture_health_set_visible(struct obs_pipewire_capture_health *health, bool visible,
							   int64_t now_us)
{
	if (visible && !health->visible && health->state == OBS_PIPEWIRE_CAPTURE_WAITING)
		health->wait_started_us = now_us;

	health->visible = visible;
}

static inline bool obs_pipewire_capture_health_frame(struct obs_pipewire_capture_health *health)
{
	if (health->state != OBS_PIPEWIRE_CAPTURE_WAITING)
		return false;

	health->state = OBS_PIPEWIRE_CAPTURE_LIVE;
	return true;
}

static inline void obs_pipewire_capture_health_fail(struct obs_pipewire_capture_health *health)
{
	health->state = OBS_PIPEWIRE_CAPTURE_FAILED;
}

static inline enum obs_pipewire_capture_status
obs_pipewire_capture_health_status(const struct obs_pipewire_capture_health *health, int64_t now_us)
{
	/* The timeout is advisory: a late first frame can still make this attempt live. */
	if (health->state == OBS_PIPEWIRE_CAPTURE_WAITING && health->visible && now_us >= health->wait_started_us &&
	    (uint64_t)now_us - (uint64_t)health->wait_started_us >= UINT64_C(5000000))
		return OBS_PIPEWIRE_CAPTURE_FAILED;

	return health->state;
}
