{
  perSystem = {mkFtPackage, ...}: {
    packages.fdf-map-converter = mkFtPackage {
      dir = "tools/fdf-map-converter";
      description = "A heightmap image to FDF map file converter";
      mainProgram = "fdfMapConverter";
    };
  };
}
