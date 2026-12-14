{
  perSystem = {mkFtPackage, ...}: {
    packages.ft_ls = mkFtPackage {
      dir = "pcc/ft_ls";
      description = "A simple clone of ls(1)";
      deps = ["libft"];
      mainProgram = "ft_ls";
    };
  };
}
