{
  perSystem = {mkFtPackage, ...}: {
    # Installs fdf, plus the test maps in share/fdf/maps.
    # Run e.g. `fdf $out/share/fdf/maps/42.fdf`
    packages.fdf = mkFtPackage {
      dir = "milestone-2/fdf";
      description = "Wireframe renderer for height maps";
      deps = ["libft" "ft_printf" "get_next_line" "minilibx"];
      mainProgram = "fdf";

      postInstall = ''
        mkdir -p $out/share/fdf
        cp -r ../milestone-2/fdf/test_maps $out/share/fdf/maps
      '';
    };
  };
}
