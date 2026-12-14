_: {
  perSystem = {
    pkgs,
    lib,
    ...
  }: {
    packages.minilibx = pkgs.stdenv.mkDerivation {
      pname = "minilibx";
      version = "0.0.0";

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../central/minilibx";

      nativeBuildInputs = with pkgs; [
        cmake
        libx11.dev
        libxext.dev
        xorgproto
      ];
      buildInputs = with pkgs; [
        libx11
        libxext
      ];

      meta = {
        description = "A text output and processing library";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
      };
    };
  };
}
