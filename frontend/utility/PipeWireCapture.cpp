#include "PipeWireCapture.hpp"

#include <string_view>
#include <unordered_set>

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

std::vector<OBSSource> GetUnreadySources(obs_source_t *programSource)
{
	if (!programSource) {
		return {};
	}

	// Keep references and walk iteratively: scene enumeration holds the scene's locks,
	// and the same group, scene or source may be referenced by several visible items.
	std::vector<OBSSource> pending{programSource};
	std::unordered_set<obs_source_t *> seen;
	std::vector<OBSSource> unready;
	for (size_t i = 0; i < pending.size(); ++i) {
		obs_source_t *source = pending[i];
		if (!source || !seen.insert(source).second) {
			continue;
		}

		if (obs_source_get_type(source) == OBS_SOURCE_TYPE_TRANSITION) {
			obs_source_enum_active_sources(
				source,
				[](obs_source_t *, obs_source_t *child, void *data) {
					static_cast<std::vector<OBSSource> *>(data)->emplace_back(child);
				},
				&pending);
			continue;
		}

		if (auto *scene = obs_group_or_scene_from_source(source)) {
			obs_scene_enum_items(
				scene,
				[](obs_scene_t *, obs_sceneitem_t *item, void *data) {
					if (obs_sceneitem_visible(item)) {
						auto &sources = *static_cast<std::vector<OBSSource> *>(data);
						sources.emplace_back(obs_sceneitem_get_source(item));
					}
					return true;
				},
				&pending);
			continue;
		}

		const Status status = GetStatus(source);
		if (status == Status::Waiting || status == Status::Failed) {
			unready.emplace_back(source);
		}
	}
	return unready;
}

} // namespace PipeWireCapture
