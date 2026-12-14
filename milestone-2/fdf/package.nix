{
  perSystem = {mkFtPackage, ...}: let
    # Installs fdf, plus the test maps in share/fdf/maps.
    # Run e.g. `fdf $out/share/fdf/maps/42.fdf`
    fdf = args:
      mkFtPackage ({
          dir = "milestone-2/fdf";
          description = "Wireframe renderer for height maps";
          mainProgram = "fdf";

          postInstall = ''
            mkdir -p $out/share/fdf
            cp -r ../milestone-2/fdf/test_maps $out/share/fdf/maps
          '';
        }
        // args);
  in {
    packages = {
      fdf = fdf {deps = ["libft" "ft_printf" "get_next_line" "minilibx"];};
      # On the SDL2 MiniLibX
      fdf-sdl2 = fdf {
        pname = "fdf-sdl2";
        deps = ["libft" "ft_printf" "get_next_line" "minilibx-sdl2"];
      };
    };
  };
}
