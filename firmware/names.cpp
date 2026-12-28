// What each buddy is called on screen. The names come from names/names.txt, by way of names/names.py.
#include "characters.h"
#include "given_names.h"
#include <cstring>

const char* nameOf(int which) {
  const char* name = characters[which].name;
  for (auto& given : GIVEN_NAMES) if (!strcmp(given[0], name)) return given[1];
  return name;
}
