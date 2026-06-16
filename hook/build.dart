import 'package:native_toolchain_c/native_toolchain_c.dart';
import 'package:hooks/hooks.dart';
import 'package:path/path.dart';

void main(List<String> args) async {
  await build(args, (config, output) async {
    final packageName = config.packageName;
    final libDir = join(config.packageRoot.toFilePath(), 'lib');
    final sourceDir = join(libDir, 'cpp_src');

    final builder = CBuilder.library(
      name: packageName,
      packageName: packageName,
      assetName: '${packageName}_bindings_generated.dart',
      includes: [sourceDir],
      sources: [
        join(sourceDir, 'universal_bridge.cpp'),
        join(sourceDir, 'central_engine.cpp'),
      ],
      // Linux/Android မှာ C++ Standard Library ကို Link လုပ်ဖို့ ပြောလိုက်တာပါ
      flags: ['-lstdc++'],
    );

    await builder.run(input: config, output: output);
  });
}
