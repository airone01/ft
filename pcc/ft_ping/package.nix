{
  perSystem = {mkFtPackage, ...}: {
    packages.ft_ping = mkFtPackage {
      dir = "pcc/ft_ping";
      description = "A re-implementation of inetutils' ping(8)";
      mainProgram = "ft_ping";
    };
  };
}
