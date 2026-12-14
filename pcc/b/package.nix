{lib, ...}: {
  perSystem = {
    mkFtPackage,
    pkgs,
    ...
  }: {
    # B compiles to i386 assembly: only packaged where it can be assembled
    packages = lib.mkIf pkgs.stdenv.hostPlatform.isx86_64 {
      b = mkFtPackage {
        dir = "pcc/b";
        pname = "b";
        description = "A compiler from B to i386 assembly, with libb";
        nativeBuildInputs = [pkgs.bison pkgs.flex];
        mainProgram = "B";
        platforms = ["x86_64-linux"];
      };
    };
  };
}
