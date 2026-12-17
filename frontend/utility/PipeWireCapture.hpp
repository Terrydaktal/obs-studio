#pragma once

#include <obs.hpp>

#include <vector>

namespace PipeWireCapture {

enum class Status : long long {
	Unsupported = -1,
	Unselected = 0,
	Waiting = 1,
	Live = 2,
	Failed = 3,
};

Status GetStatus(obs_source_t *source);
void Retry(obs_source_t *source);
std::vector<OBSSource> GetUnreadySources(obs_source_t *programSource);

} // namespace PipeWireCapture
