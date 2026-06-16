#pragma once

#include <mutex>
#include <queue>

#include "universal_bridge.h"

class CentralEngine {
 private:
  std::queue<UniversalPacket> response_queue;
  std::mutex queue_mutex;

 public:
  CentralEngine() = default;
  ~CentralEngine();

  // 🚀 ၁။ Dart က Request ပို့လိုက်ရင် ဗဟိုကနေ လက်ခံပြီး အလုပ်ခွဲမည့်နေရာ
  // cpp ကလည်း ဒီနေရာကနေ ပဲ သွားမှာ
  int handleOnceRequest(UniversalPacket packet);
  int handleStreamRequest(UniversalPacket packet);

  // cpp ကဒီကနေ လှမ်းထည့်ပေးမယ်
  void pushResponse(int32_t reply_id, int32_t data_type, const uint8_t* data,
                    int32_t length);
  // 📤 ၃။ Dart က Polling လာလုပ်ရင် ထုတ်ပေးမည့် ဂိတ်
  // dart ကနေ loop နဲ့ စောင့်ကြည့်မှာ

  bool popResponse(UniversalPacket* out_packet);
};

extern CentralEngine* g_central_engine;