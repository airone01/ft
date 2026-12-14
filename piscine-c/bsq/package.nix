{
  perSystem = {mkFtPackage, ...}: {
    packages.bsq = mkFtPackage {
      dir = "piscine-c/bsq";
      description = "Finds the biggest square in a map";
      deps = ["libft"];
      mainProgram = "bsq";
    };
  };
}
