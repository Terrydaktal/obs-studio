/* SPDX-License-Identifier: GPL-2.0-or-later */

#include "../capture-health.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                      \
	do {                                                                  \
		if (!(condition)) {                                           \
			fprintf(stderr, "%s:%d: %s\n", __func__, __LINE__, #condition); \
			exit(EXIT_FAILURE);                                   \
		}                                                             \
	} while (0)

/* Opening a capture does not make it live; the first usable frame does. */
static void check_first_frame_and_static_capture(void)
{
	struct obs_pipewire_capture_health health = {0};
	CHECK(obs_pipewire_capture_health_status(&health, 100) == OBS_PIPEWIRE_CAPTURE_IDLE);
	CHECK(!obs_pipewire_capture_health_frame(&health));

	obs_pipewire_capture_health_set_visible(&health, true, 200);
	obs_pipewire_capture_health_begin(&health, 300);
	CHECK(obs_pipewire_capture_health_status(&health, 300) == OBS_PIPEWIRE_CAPTURE_WAITING);
	CHECK(obs_pipewire_capture_health_frame(&health));
	CHECK(!obs_pipewire_capture_health_frame(&health));
	CHECK(obs_pipewire_capture_health_status(&health, 60000000) == OBS_PIPEWIRE_CAPTURE_LIVE);
}

/* Five seconds without a first frame is advisory, not a hard failure. */
static void check_timeout_and_late_frame(void)
{
	struct obs_pipewire_capture_health health = {0};
	obs_pipewire_capture_health_set_visible(&health, true, 0);
	obs_pipewire_capture_health_begin(&health, 1000000);
	CHECK(obs_pipewire_capture_health_status(&health, 5999999) == OBS_PIPEWIRE_CAPTURE_WAITING);
	CHECK(obs_pipewire_capture_health_status(&health, 6000000) == OBS_PIPEWIRE_CAPTURE_FAILED);

	CHECK(obs_pipewire_capture_health_frame(&health));
	CHECK(obs_pipewire_capture_health_status(&health, 7000000) == OBS_PIPEWIRE_CAPTURE_LIVE);
}

/* Hidden time does not count. Only a real transition to visible restarts the clock. */
static void check_visibility_and_fresh_deadline(void)
{
	struct obs_pipewire_capture_health health = {0};
	obs_pipewire_capture_health_begin(&health, 0);
	CHECK(obs_pipewire_capture_health_status(&health, 8000000) == OBS_PIPEWIRE_CAPTURE_WAITING);

	obs_pipewire_capture_health_set_visible(&health, true, 8000000);
	obs_pipewire_capture_health_set_visible(&health, true, 11000000);
	CHECK(obs_pipewire_capture_health_status(&health, 12999999) == OBS_PIPEWIRE_CAPTURE_WAITING);
	CHECK(obs_pipewire_capture_health_status(&health, 13000000) == OBS_PIPEWIRE_CAPTURE_FAILED);

	obs_pipewire_capture_health_set_visible(&health, false, 14000000);
	CHECK(obs_pipewire_capture_health_status(&health, 25000000) == OBS_PIPEWIRE_CAPTURE_WAITING);
	obs_pipewire_capture_health_set_visible(&health, true, 30000000);
	CHECK(obs_pipewire_capture_health_status(&health, 34999999) == OBS_PIPEWIRE_CAPTURE_WAITING);
	CHECK(obs_pipewire_capture_health_status(&health, 35000000) == OBS_PIPEWIRE_CAPTURE_FAILED);
}

/* Hard error is immediate and sticky until a new attempt. Reset keeps visibility. */
static void check_hard_failure_retry_and_reset(void)
{
	struct obs_pipewire_capture_health health = {0};
	obs_pipewire_capture_health_set_visible(&health, true, 0);
	obs_pipewire_capture_health_begin(&health, 100);
	obs_pipewire_capture_health_fail(&health);
	CHECK(obs_pipewire_capture_health_status(&health, 101) == OBS_PIPEWIRE_CAPTURE_FAILED);
	CHECK(!obs_pipewire_capture_health_frame(&health));

	obs_pipewire_capture_health_begin(&health, 8000000);
	CHECK(obs_pipewire_capture_health_status(&health, 8000000) == OBS_PIPEWIRE_CAPTURE_WAITING);
	CHECK(obs_pipewire_capture_health_frame(&health));
	obs_pipewire_capture_health_fail(&health);
	CHECK(obs_pipewire_capture_health_status(&health, 8000001) == OBS_PIPEWIRE_CAPTURE_FAILED);

	obs_pipewire_capture_health_reset(&health);
	CHECK(obs_pipewire_capture_health_status(&health, 9000000) == OBS_PIPEWIRE_CAPTURE_IDLE);
	obs_pipewire_capture_health_begin(&health, 10000000);
	CHECK(obs_pipewire_capture_health_status(&health, 15000000) == OBS_PIPEWIRE_CAPTURE_FAILED);
}

int main(void)
{
	check_first_frame_and_static_capture();
	check_timeout_and_late_frame();
	check_visibility_and_fresh_deadline();
	check_hard_failure_retry_and_reset();
	return EXIT_SUCCESS;
}
