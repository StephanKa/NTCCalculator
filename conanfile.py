"""Conanfile module for this project."""
from conan import ConanFile
from conan.tools.cmake import CMakeToolchain


class ProjectConan(ConanFile):
    """This class defines the handling for different setups."""

    settings = 'os', 'compiler', 'build_type', 'arch'
    generators = 'CMakeDeps'

    def requirements(self):
        """Override the requirements method and define packages depending on the arch type."""
        self.requires('catch2/3.8.0')

    def generate(self):
        """Generate the toolchain without modifying local user presets."""
        cmake = CMakeToolchain(self)
        cmake.user_presets_path = False
        cmake.generate()

    def build(self):
        """Override the build method."""
        cmake = CMakeToolchain(self)
        cmake.configure()
        cmake.build()
