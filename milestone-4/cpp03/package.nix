{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp03 = mkFtPackage {
      dir = "milestone-4/cpp03";
      description = "The exercises of C++ module 03";
    };
  };
}
