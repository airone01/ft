{
  perSystem = {mkFtPackage, ...}: {
    packages.nm = mkFtPackage {
      dir = "pcc/nm";
      description = "A simple clone of nm(1) for ELF-32/64 files";
      mainProgram = "nm";
    };
  };
}
