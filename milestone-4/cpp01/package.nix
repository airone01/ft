{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp01 = mkFtPackage {
      dir = "milestone-4/cpp01";
      description = "The exercises of C++ module 01";
    };
  };
}
