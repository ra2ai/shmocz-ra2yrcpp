#pragma once
#include "ra2/yrpp_export.hpp"

#include <functional>

namespace ra2 {
struct EventEntry {
  const EventClass* e;
  int timing;
  int index;
};

struct EventListCtx {
  int count;
  int head;
  int tail;
  EventClass* list;
  int* timings;
  int length;

  template <typename EListT>
  static EventListCtx from_eventlist(EListT* E) {
    return {E->Count, E->Head,    E->Tail,
            E->List,  E->Timings, (sizeof(E->List) / sizeof(*E->List))};
  }
};

struct EventListUtil {
  static EventEntry get_event(EventListCtx* C, int i) {
    auto ix = static_cast<int>((C->head + i) & (C->length - 1));
    return EventEntry{&C->list[ix], C->timings[ix], i};
  }

  template <typename EListT>
  static EventEntry convert_event(EListT* list, const EventClass* E) {
    auto ix = (E - list->List) / sizeof(*E);
    // FIXME  wrong ix
    return EventEntry{&list->List[ix], list->Timings[ix], static_cast<int>(ix)};
  }

  static void elist_apply(EventListCtx* C,
                          std::function<bool(const EventEntry& e)> fn);

  template <typename EListT>
  static void apply(EListT* list, std::function<bool(const EventEntry& e)> fn) {
    auto C = EventListCtx::from_eventlist(list);
    return elist_apply(&C, fn);
  }
};

};  // namespace ra2
