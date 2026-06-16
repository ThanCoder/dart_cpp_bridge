#include "central_engine.h"

#include <cstring>
#include <iostream>
#include <thread>

CentralEngine* g_central_engine = nullptr;

// --- 📥 ၂။ ဒေတာတွေကို ဗဟို Queue ထဲ စုထည့်ပေးမည့် သန့်ရှင်းသော လုပ်ဆောင်ချက် ---
// cpp ကနေ လှမ်းထည့်ပေးမှာ
void CentralEngine::pushResponse(int32_t reply_id, int32_t data_type,
                                 const uint8_t* data, int32_t length) {
  UniversalPacket res_packet;
  res_packet.message_id = 0;  // response အတွက် id မလိုလို့ ၀ ထားမယ်
  res_packet.reply_id = reply_id;  // ဘယ် request ရဲ့ ရလဒ်လဲဆိုတာ သိအောင် (အရေးကြီး!)
  res_packet.send_id = 0;
  res_packet.data_type = data_type;
  res_packet.data_length = length;

  // Memory အသစ်ဆောက်ပြီး ဒေတာ ကူးထည့်မယ်
  res_packet.data_bytes = new uint8_t[length];
  std::memcpy(res_packet.data_bytes, data, length);

  // Multiple Thread တွေက ပြိုင်တူ လာထည့်ရင် Queue မပျက်အောင် Lock ချခြင်း
  std::lock_guard<std::mutex> lock(queue_mutex);
  response_queue.push(res_packet);
}

// --- 📤 ၃။ Dart က လာတောင်းရင် ထုတ်ပေးမည့် လုပ်ဆောင်ချက် ---
bool CentralEngine::popResponse(UniversalPacket* out_packet) {
  std::lock_guard<std::mutex> lock(queue_mutex);
  if (response_queue.empty()) {
    return false;
  }

  UniversalPacket front_packet = response_queue.front();

  // Pointer ရော ဒေတာတွေရော အကုန်လုံးကို out_packet ထဲ ကူးပေးလိုက်တာ
  *out_packet = front_packet;

  response_queue.pop();
  return true;
}

// --- 🚀 ၁။ Dart Request Router (၅ စက္ကန့် Delay နှင့် Background Thread ခွဲခြင်း) ---
// dart ကနေ ပို့လာမှာ
// ဒီနေရာကနေ cpp ကစောင့်ဖတ်ရမှာ
//
// ပြန်ပို့ဖို့မပူထိဘူး global ver ထုတ်ထားပြီးပြီ cpp အတွက်
int CentralEngine::handleOnceRequest(UniversalPacket packet) {
  int32_t req_id = packet.message_id;
  int32_t req_type = packet.data_type;

  std::cout << "[C++ Engine] Got Request ID: " << req_id
            << ". Starting 5s background work..." << std::endl;

  // ၅ စက္ကန့် ကြာမည့် လုပ်ငန်းစဉ်ကို သီးသန့် Thread ခွဲမောင်းနှင်ခြင်း
  std::thread bg_worker([this, req_id, req_type]() {
    // ၅ စက္ကန့် စောင့်ခိုင်းထားခြင်း
    std::this_thread::sleep_for(std::chrono::seconds(5));

    std::string mock_result = "Success! Record data from Binary DB Engine.";

    // ✨ အလုပ်ပြီးတာနဲ့ မိမိရဲ့ကိုယ်ပိုင် pushResponse ကို သုံးပြီး ဗဟို Queue ထဲ ဒေတာ ထည့်လိုက်ပြီ!
    this->pushResponse(req_id, req_type, (const uint8_t*)mock_result.c_str(),
                       mock_result.length());

    std::cout << "[C++ Engine] 5s Background work done for Request ID: "
              << req_id << std::endl;
  });

  // ၎င်း Thread ကို လွတ်လပ်စွာ အလုပ်လုပ်ခွင့်ပေးပြီး handleOnceRequest ကနေ ချက်ချင်း လှည့်ပြန်မယ်
  // (ဒါမှ Dart ဆီကို Ack သွားနိုင်မှာဖြစ်လို့)
  bg_worker.detach();
  return 1;
}