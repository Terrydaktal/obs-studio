#include "PipeWireCapture.hpp"

#include <string_view>

namespace PipeWireCapture {

static bool IsScreenCast(obs_source_t *source)
{
	const char *id = source ? obs_source_get_unversioned_id(source) : nullptr;
	if (!id) {
		return false;
	}

	const std::string_view sourceId(id);
	return sourceId == "pipewire-desktop-capture-source" || sourceId == "pipewire-window-capture-source" ||
	       sourceId == "pipewire-screen-capture-source";
}

Status GetStatus(obs_source_t *source)
{
	if (!IsScreenCast(source)) {
		return Status::Unsupported;
	}

	calldata_t data = {};
	long long status;
	const bool supported = proc_handler_call(obs_source_get_proc_handler(source), "get_capture_status", &data) &&
			       calldata_get_int(&data, "status", &status);
	calldata_free(&data);

	if (!supported || status < static_cast<long long>(Status::Unselected) ||
	    status > static_cast<long long>(Status::Failed)) {
		return Status::Unsupported;
	}
	return static_cast<Status>(status);
}

void Retry(obs_source_t *source)
{
	if (!IsScreenCast(source)) {
		return;
	}

	calldata_t data = {};
	proc_handler_call(obs_source_get_proc_handler(source), "retry_capture", &data);
	calldata_free(&data);
}

} // namespace PipeWireCapture
