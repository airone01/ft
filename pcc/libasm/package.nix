{lib, ...}: {
  perSystem = {
    config,
    mkFtPackage,
    pkgs,
    ...
  }: let
    # x86-64 assembly: only packaged where it can run
    supported = pkgs.stdenv.hostPlatform.isx86_64;
  in {
    packages = lib.mkIf supported {
      libasm = mkFtPackage {
        dir = "pcc/libasm";
        description = "A standard library in System V AMD64 assembly";
        library = true;
        doCheck = true;
        nativeBuildInputs = [pkgs.nasm];
        platforms = ["x86_64-linux"];
      };
    };
    checks = lib.mkIf supported {
      libasm = config.packages.libasm;
    };
  };
}
