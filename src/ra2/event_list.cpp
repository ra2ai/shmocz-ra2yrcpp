#include "ra2/event_list.hpp"

using namespace ra2;

void EventListUtil::elist_apply(EventListCtx* C,
                                std::function<bool(const EventEntry& e)> fn) {
  for (auto i = 0; i < C->count; i++) {
    auto e = get_event(C, i);
    if (fn(e)) {
      break;
    }
  }
}
