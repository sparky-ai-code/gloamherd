#pragma once
#include <string>
// Which key does what. Mouse buttons count as keys, by their Windows codes.
enum Bind { KB_FWD, KB_BACK, KB_LEFT, KB_RIGHT, KB_JUMP, KB_SPRINT, KB_DIVE, KB_USE, KB_SUCK, KB_SHOOT, KB_MAP, KB_BOOK, KB_SLOT1, KB_SPARKS = KB_SLOT1 + 4, KB_SLOT7 = KB_SLOT1 + 6, BINDS };
extern int g_key[BINDS]; extern int g_bindWait; // the action that waits for its new key, or -1
void defaultKeys(); bool canBind(int vk); void bindKey(int action, int vk); // a key that was in use swaps places
std::string keyName(int vk); const char* bindLabel(int action); std::string keyOf(int action);
std::string keyed(const std::string& s); // swaps the usual keys in a hint for the ones the player chose
std::string saveKeys(); void loadKeys(const std::string& line);
