#pragma once
// Function type and address
//
// Some data from SharpPluginLoader 3.1.0：
//   Assets/Common/AddressRecords.json 和 SharpPluginLoader.Core/Quest.cs

#include <cstdint>

#include "game_image.h"

namespace game_fn {
using MainUpdateFn = uint64_t (*)(void *main);
using AcceptQuestFn = uint64_t (*)(void *quest_mgr, int quest_id, uint8_t unk);
using DepartOnQuestFn = uint64_t (*)(void *quest_mgr, uint8_t unk);
using AbandonQuestFn = uint64_t (*)(void *quest_mgr, uint32_t unk);
using QuestMgrFn = uint64_t (*)(void *quest_mgr);
using FindMasterPlayerFn = void *(*)(void *player_mgr);
using DisplayPopupFn = void (*)(void *gui, const char *message, float duration, float delay,
                                bool unk, float x, float y);

// hooked funtion
extern MainUpdateFn main_update;
extern AcceptQuestFn accept_quest;
extern DepartOnQuestFn depart_on_quest;
extern AbandonQuestFn abandon_quest;
extern QuestMgrFn return_from_quest;
extern QuestMgrFn cancel_quest; // optional
extern QuestMgrFn leave_quest;  // optional
extern FindMasterPlayerFn find_master_player;
extern DisplayPopupFn display_popup; // optional

bool ResolveAll(const Image &image);
} // namespace game_fn
