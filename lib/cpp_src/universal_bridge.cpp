#include "universal_bridge.h"

#include <cstdint>
#include <cstring>

#include "central_engine.h"

// --- extern "C" Functions Implementation ---

void init_universal_engine() {
  if (g_central_engine != nullptr) return;
  g_central_engine = new CentralEngine();
}
void release_universal_engine() {
  if (g_central_engine == nullptr) return;
  delete g_central_engine;
  g_central_engine = nullptr;
}

int native_send_once_packet(UniversalPacket packet) {
  if (g_central_engine == nullptr) return 0;
  return g_central_engine->handleOnceRequest(packet);
}
//1 ဆိုရှိတယ် 0 မရှိဘူး
// data == 1 ? yes else no
int universal_poll_response(UniversalPacket* out_packet) {
  if (g_central_engine == nullptr || out_packet == nullptr) return 0;
  return g_central_engine->popResponse(out_packet) ? 1 : 0;
}

void native_free_packet_bytes(uint8_t* ptr) {
  if (ptr != nullptr) {
    delete[] ptr;  // Dart ဘက်က သုံးပြီးလို့ လှမ်းပေးတဲ့ memory ကို သန့်ရှင်းရေးလုပ်တာ
  }
}
