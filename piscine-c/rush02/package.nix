{
  perSystem = {mkFtPackage, ...}: {
    packages.rush02 = mkFtPackage {
      dir = "piscine-c/rush02";
      description = "Writes numbers in words";
      deps = ["libft"];
      mainProgram = "rush02_ex00";
    };
  };
}
