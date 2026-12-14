{lib, ...}: {
  perSystem = {
    config,
    pkgs,
    ...
  }: {
    # Installs fdf, plus the test maps in share/fdf/maps.
    # Run e.g. `fdf $out/share/fdf/maps/42.fdf`
    packages.fdf = pkgs.stdenv.mkDerivation {
      pname = "fdf";
      version = lib.trim (builtins.readFile ./version.txt);

      # This project plus the shared CMake helpers it includes
      src = lib.fileset.toSource {
        root = ../..;
        fileset = lib.fileset.unions [./. ../../cmake];
      };
      cmakeDir = "../milestone-2/fdf";

      nativeBuildInputs = [pkgs.cmake];
      buildInputs = [
        config.packages.libft
        config.packages.ft_printf
        config.packages.get_next_line
        config.packages.minilibx
        pkgs.libx11
        pkgs.libxext
        pkgs.xorgproto
      ];

      postInstall = ''
        mkdir -p $out/share/fdf
        cp -r ../milestone-2/fdf/test_maps $out/share/fdf/maps
      '';

      meta = {
        description = "Wireframe renderer for height maps";
        maintainers = [lib.maintainers.airone01];
        license = lib.licenses.mit;
        mainProgram = "fdf";
      };
    };
  };
}
