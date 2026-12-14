{
  perSystem = {mkFtPackage, ...}: {
    packages.rush01 = mkFtPackage {
      dir = "piscine-c/rush01";
      description = "Solves the 4x4 skyscrapers puzzle";
      deps = ["libft"];
      mainProgram = "rush01_ex00";
    };
  };
}
