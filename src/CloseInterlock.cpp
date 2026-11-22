#include "CloseInterlock.h"

void CloseInterlock::defer(size_t index, const char *source) {
  if (index < kCommandableCount) pending_[index] = source != nullptr ? source : "?";
}

void CloseInterlock::cancel(size_t index) {
  if (index < kCommandableCount) pending_[index] = nullptr;
}

bool CloseInterlock::isPending(size_t index) const {
  return index < kCommandableCount && pending_[index] != nullptr;
}

bool CloseInterlock::anyPending() const {
  for (const char *p : pending_) {
    if (p != nullptr) return true;
  }
  return false;
}

bool CloseInterlock::release(bool allowed, const char *(&sources)[kCommandableCount]) {
  for (const char *&s : sources) s = nullptr;
  if (!allowed || !anyPending()) return false;
  for (size_t i = 0; i < kCommandableCount; ++i) {
    sources[i] = pending_[i];
    pending_[i] = nullptr;
  }
  return true;
}
