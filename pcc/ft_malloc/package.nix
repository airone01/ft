_: {
  perSystem = {
    lib,
    pkgs,
    ...
  }: {
    packages.ft_malloc = pkgs.stdenv.mkDerivation {
      pname = "ft_malloc";
      version = lib.trim (builtins.readFile ./version.txt);

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../pcc/ft_malloc";

      nativeBuildInputs = [pkgs.cmake];

      meta = {
        description = "A malloc(3) clone without brk(3)";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
      };
    };
  };
}
