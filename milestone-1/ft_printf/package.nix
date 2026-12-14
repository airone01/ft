_: {
  perSystem = {
    config,
    pkgs,
    lib,
    ...
  }: {
    packages.ft_printf = pkgs.stdenv.mkDerivation {
      pname = "ft_printf";
      version = lib.trim (builtins.readFile ./version.txt);

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../milestone-1/ft_printf";

      nativeBuildInputs = [
        pkgs.cmake
        config.packages.libft
      ];

      meta = {
        description = "A text output and processing library";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
      };
    };
  };
}
