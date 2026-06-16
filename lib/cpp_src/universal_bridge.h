#pragma once

#include <cstdint>

#if defined(_WIN32)
#define FFI_EXPORT __declspec(dllexport)
#else
#define FFI_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { NO_RETURN = 100, WAIT_RETURN = 200 } Native_Request_Type;

typedef struct {
  int32_t message_id;  // ဒီ Packet ရဲ့ သီးသန့် ID
  int32_t native_return_type;  // ဒီ Packet ရဲ့ သီးသန့် ID
  int32_t reply_id;  // Request ရဲ့ message_id ကို ပြန်ထည့်ပေးရန် (မလိုရင် 0 ထား)
  int32_t send_id;  // ဘယ်သူက ပို့တာလဲ (Isolate ID / Session ID)
  int32_t data_type;  // ဘာဒေတာလဲ (Data type ID - Core နဲ့ Dart ပဲ သိမယ်)
  int32_t data_length;  // Byte length
  uint8_t* data_bytes;  // Raw memory block

} UniversalPacket;

// ၂။ Lifecycle API
FFI_EXPORT void init_universal_engine();
FFI_EXPORT void release_universal_engine();

// ၃။ အဝင်လမ်းကြောင်း (Gateways)
// 
// A. ပုံမှန် Once Request/Response Events များအတွက်
// 
// send dart event

FFI_EXPORT int native_send_once_packet(UniversalPacket packet);

// dart ဘက်ကနေ စောင့်ဖတ်မယ်
//
// data == 1 ? yes else no
//
//  1 ဆိုရှိတယ် 0 မရှိဘူး
FFI_EXPORT int universal_poll_response(UniversalPacket* out_packet);

/// free dark packet bytes
FFI_EXPORT void native_free_packet_bytes(uint8_t* ptr);
#ifdef __cplusplus
}
#endif