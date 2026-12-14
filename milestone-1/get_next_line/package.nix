_: {
  perSystem = {
    config,
    pkgs,
    lib,
    ...
  }: {
    packages.get_next_line = pkgs.stdenv.mkDerivation {
      pname = "get_next_line";
      version = lib.trim (builtins.readFile ./version.txt);

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../milestone-1/get_next_line";

      nativeBuildInputs = [
        pkgs.cmake
        config.packages.libft
      ];

      meta = {
        description = "A text input and processing library";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
      };
    };
  };
}
