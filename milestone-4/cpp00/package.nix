{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp00 = mkFtPackage {
      dir = "milestone-4/cpp00";
      description = "The exercises of C++ module 00";
    };
  };
}
