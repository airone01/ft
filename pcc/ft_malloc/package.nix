{
  perSystem = {
    config,
    mkFtPackage,
    ...
  }: {
    packages.ft_malloc = mkFtPackage {
      dir = "pcc/ft_malloc";
      description = "A malloc(3) clone without brk(3)";
      library = true;
      doCheck = true;
    };
    checks.ft_malloc = config.packages.ft_malloc;
  };
}
