import 'dart:async';
import 'dart:ffi';
import 'package:dart_cpp_bridge/dart_cpp_bridge_bindings_generated.dart';
import 'package:ffi/ffi.dart';

void main() async {
  final nativeBridge = SmartNativeBridge();
  nativeBridge.init();

  nativeBridge.sendRequest(
    dataType: 1,
    payload: "i am payload",
    nativeRequestType: .waitReturn,
  );
  await nativeBridge.sendRequest(
    dataType: 2,
    payload: "i am payload",
    nativeRequestType: .waitReturn,
  );

  print('program stop');
}

enum NativeRequestType {
  noReturn,
  waitReturn;

  Native_Request_Type get toNative {
    if (this == .waitReturn) return Native_Request_Type.WAIT_RETURN;
    return Native_Request_Type.NO_RETURN;
  }

  int get toNativeCode => toNative.value;
}

class SmartNativeBridge {
  int _nextMessageId = 0;

  void init() {
    init_universal_engine();
  }

  /// [dataType] - ဘာအလုပ်လဲဆိုတဲ့ ID (ဥပမာ - 999 = Get DB, 888 = Stop Audio)
  /// [payload] - ပို့ချင်တဲ့ String စာသား ဒေတာ
  /// [hasReturn] - true ဆိုရင် ရလဒ်စောင့်ပြီး ခဏတာ Polling လုပ်မယ်၊ false ဆိုရင် ပို့ပြီး တန်းပြန်မယ် (No Return)
  Future<String> sendRequest({
    required int dataType,
    required String payload,
    NativeRequestType nativeRequestType = .noReturn,
  }) async {
    final completer = Completer<String>();
    final int currentId = _nextMessageId++;

    final payloadBytes = payload.codeUnits;
    final payloadBufferPtr = calloc<Uint8>(payloadBytes.length);
    payloadBufferPtr.asTypedList(payloadBytes.length).setAll(0, payloadBytes);

    final Pointer<UniversalPacket> packet = calloc<UniversalPacket>();
    packet.ref.message_id = currentId;
    packet.ref.native_return_type = nativeRequestType.toNativeCode;
    packet.ref.send_id = 1;
    packet.ref.reply_id = 0;
    packet.ref.data_type = dataType;
    packet.ref.data_length = payloadBytes.length;
    packet.ref.data_bytes = payloadBufferPtr;

    print(
      "[Dart Bridge] Sending Request ID: $currentId (Type: $dataType, HasReturn: $dataType)",
    );
    final isOk = native_send_once_packet(packet.ref);

    //mem ပြန်လွတ်
    calloc.free(payloadBufferPtr);
    calloc.free(packet);

    if (isOk != 1) {
      completer.completeError("Engine failed to acknowledge request.");
      // return await completer.future;
    }
    // return လားစစ်မယ်
    if (nativeRequestType == .noReturn) {
      print(
        "[Dart Bridge] Fire-and-Forget Request sent successfully. No polling needed.",
      );
      completer.complete("Success");
    }

    ///**************Wait Result***************** */
    Timer.periodic(Duration(milliseconds: 100), (timer) {
      final outPacket = calloc<UniversalPacket>();
      // C++ Queue ထဲ သွားမေးမယ် (1 = ဒေတာရှိတယ်၊ 0 = မရှိသေးဘူး)
      if (universal_poll_response(outPacket) == 1) {
        final replayId = outPacket.ref.reply_id;
        if (replayId == currentId) {
          final dataLen = outPacket.ref.data_length;
          final dataBytesPtr = outPacket.ref.data_bytes;

          final byteList = dataBytesPtr.asTypedList(dataLen);
          final res = String.fromCharCodes(byteList);

          print(
            "[Dart Bridge] Data received for Request ID: $currentId. Stopping polling loop.",
          );

          // 🛑 Polling Loop အား ချက်ချင်း ရပ်ပစ်ခြင်း
          timer.cancel();

          native_free_packet_bytes(dataBytesPtr.cast<Int>());

          completer.complete(res);
        }
      }

      calloc.free(outPacket);
    });

    return completer.future;
  }

  void dispose() {
    release_universal_engine();
  }
}
