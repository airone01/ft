_: {
  perSystem = {
    config,
    lib,
    pkgs,
    ...
  }: {
    packages.libasm = pkgs.stdenv.mkDerivation (finalAttrs: {
      pname = "libasm";
      version = lib.trim (builtins.readFile ./version.txt);

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../pcc/libasm";

      nativeBuildInputs = [pkgs.cmake pkgs.nasm];

      doCheck = true;
      cmakeFlags = [(pkgs.lib.cmakeBool "BUILD_TESTING" finalAttrs.doCheck)];

      meta = {
        description = "A standard library in System V AMD64 assembly";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
      };
    });
    checks.libasm = config.packages.libasm;
  };
}
