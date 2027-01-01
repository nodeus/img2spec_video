// history.h — snapshot-based Undo/Redo for the live modifier stack (M4).
// Included by main.cpp after the snapshot serialization helpers and the
// autosave flags it marks dirty.
#pragma once

// Snapshots serialize Device + Stack (same format as the .isw / keyframe
// snapshot helpers). Edits are debounced: a burst of slider drags produces a
// single undo step once the user stops changing values for ~500 ms.
static std::vector<std::string> s_undoStack;
static std::vector<std::string> s_redoStack;
static std::string s_histCurrent;
static std::string s_histPendingBase;
static bool s_histReady = false;
static bool s_histPending = false;
static Uint32 s_histLastEditTick = 0;
static const size_t kHistMax = 64;
static const Uint32 kHistDebounceMs = 500;

static std::string history_serialize()
{
	build_applystack();
	JSON_Value *v = json_value_init_object();
	if (!v) return std::string();
	serialize_snapshot_to_json(json_value_get_object(v));
	char *s = json_serialize_to_string(v);
	std::string out = s ? s : "";
	if (s) json_free_serialized_string(s);
	json_value_free(v);
	return out;
}

static void history_reset()
{
	s_undoStack.clear();
	s_redoStack.clear();
	s_histPending = false;
	s_histCurrent = history_serialize();
	s_histReady = true;
}

static void history_commit_pending()
{
	if (!s_histPending) return;
	s_histPending = false;
	s_undoStack.push_back(s_histPendingBase);
	if (s_undoStack.size() > kHistMax)
		s_undoStack.erase(s_undoStack.begin());
	s_redoStack.clear();
}

static void history_note_change()
{
	std::string cur = history_serialize();
	if (!s_histReady)
	{
		s_histReady = true;
		s_histCurrent = cur;
		return;
	}
	if (cur == s_histCurrent) return;
	if (!s_histPending)
	{
		s_histPending = true;
		s_histPendingBase = s_histCurrent;
	}
	s_histCurrent = cur;
	s_histLastEditTick = SDL_GetTicks();
	s_autosaveDirty = true;
	s_workspaceDirty = true;
}

static void history_set_baseline()
{
	s_histCurrent = history_serialize();
	s_histPending = false;
	s_histReady = true;
}

static void history_apply(const std::string &state)
{
	JSON_Value *v = json_parse_string(state.c_str());
	if (!v) return;
	JSON_Object *o = json_value_get_object(v);
	if (o)
		deserialize_snapshot_from_json(o);
	json_value_free(v);
	s_histCurrent = state;
	s_histReady = true;
	s_histPending = false;
	s_autosaveDirty = true;
	s_workspaceDirty = true;
	gDirty = 1;
	gDirtyPic = 1;
}

static bool history_can_undo()
{
	return s_histPending || !s_undoStack.empty();
}

static bool history_can_redo()
{
	return !s_redoStack.empty();
}

static void history_undo()
{
	history_commit_pending();
	if (s_undoStack.empty()) return;
	s_redoStack.push_back(s_histCurrent);
	std::string prev = s_undoStack.back();
	s_undoStack.pop_back();
	history_apply(prev);
}

static void history_redo()
{
	history_commit_pending();
	if (s_redoStack.empty()) return;
	s_undoStack.push_back(s_histCurrent);
	if (s_undoStack.size() > kHistMax)
		s_undoStack.erase(s_undoStack.begin());
	std::string next = s_redoStack.back();
	s_redoStack.pop_back();
	history_apply(next);
}
