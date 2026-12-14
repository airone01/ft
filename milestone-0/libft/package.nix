_: {
  perSystem = {
    config,
    pkgs,
    lib,
    ...
  }: {
    packages.libft = pkgs.stdenv.mkDerivation (finalAttrs: {
      pname = "libft";
      version = lib.trim (builtins.readFile ./version.txt);

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../milestone-0/libft";

      nativeBuildInputs = with pkgs; [cmake];
      # libft links ft_malloc publicly, so packages using libft need it too
      propagatedBuildInputs = [config.packages.ft_malloc];

      doCheck = true;
      cmakeFlags = [(pkgs.lib.cmakeBool "BUILD_TESTING" finalAttrs.doCheck)];

      meta = {
        description = "A standard library";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
      };
    });
    checks.libft = config.packages.libft;
  };
}
