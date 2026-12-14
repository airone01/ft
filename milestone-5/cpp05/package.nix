{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp05 = mkFtPackage {
      dir = "milestone-5/cpp05";
      description = "The exercises of C++ module 05";
    };
  };
}
