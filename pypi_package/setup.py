# -*- coding: utf-8 -*-
"""
Created on Wed Dec 22 13:43:58 2021

@author: voya-voja
"""
from setuptools import setup, find_packages
from setuptools.dist import Distribution


class BinaryDistribution(Distribution):
    """A distribution that holds compiled modules.

    dann5's d5, d5o and d5q are built by CMake, not by setup.py, so
    setuptools sees no ext_modules and would tag the wheel py3-none-any --
    a wheel that claims to work on every platform and every Python while
    carrying one platform's binaries for one Python. pip would then install
    it anywhere and the import would fail.

    Saying the distribution has extension modules makes the wheel carry the
    interpreter, ABI and platform tags of the Python that builds it, e.g.
    cp312-cp312-win_amd64. So build the wheel once per platform and per
    Python version, with only that build's modules in dann5/ (see
    scripts/stage-modules and .github/workflows/wheels.yml).
    """

    def has_ext_modules(self):
        return True

    def is_pure(self):
        return False

with open("README.md", "r", encoding="utf-8") as fh:
    long_description = fh.read()

setup(
    name='dann5',    # This is the name of your PyPI-package.
    version='3.0.2', # Update the version number for new releases
    author="voya-voja",
    author_email="nebojsa@nand5.onmicrosoft.com",
    description="A quantum programming integrated platform for fast learning of quantum computing concepts and development of quantum programs",
    long_description=long_description,
    long_description_content_type='text/markdown',
    url="https://github.com/voya-voja/dann5.3",
    license='GPLv3',
    classifiers=[
        'Development Status :: 3 - Alpha',
        'Development Status :: 4 - Beta',
        'Environment :: OpenStack',
        'Environment :: Plugins',
        'Environment :: Other Environment',
        'Framework :: IPython',
        'Framework :: Jupyter :: JupyterLab',
        'Framework :: Jupyter :: JupyterLab :: Extensions',
        'Intended Audience :: Developers',
        'Intended Audience :: Education',
        'Intended Audience :: Information Technology',
        'Intended Audience :: Science/Research',
        'Intended Audience :: Science/Research',
        'Intended Audience :: Financial and Insurance Industry',
        'Intended Audience :: Healthcare Industry',
        'Intended Audience :: Telecommunications Industry',
        'Intended Audience :: Other Audience',
        'License :: OSI Approved :: GNU General Public License v3 (GPLv3)',
        'Natural Language :: English',
        'Operating System :: Microsoft :: Windows :: Windows 10',
        'Operating System :: Microsoft :: Windows :: Windows 11',
        'Operating System :: MacOS :: MacOS X',
        'Operating System :: POSIX :: Linux',
        'Programming Language :: C++',
        'Programming Language :: Python :: 3.10',
        'Topic :: Security',
        'Topic :: Software Development',
        'Topic :: Scientific/Engineering :: Interface Engine/Protocol Translator',
        'Topic :: Scientific/Engineering :: Artificial Intelligence',
        'Topic :: Scientific/Engineering :: Information Analysis',
        'Topic :: Scientific/Engineering :: Mathematics',
        'Topic :: Scientific/Engineering :: Physics',
        'Topic :: Software Development :: Libraries :: Application Frameworks',
        'Topic :: Software Development :: Libraries :: Python Modules',
        'Topic :: Software Development :: Build Tools',
        'Topic :: Software Development :: Code Generators',
        'Topic :: Software Development :: Compilers',
        'Topic :: Software Development :: Debuggers',
        'Topic :: Software Development :: Interpreters',
        'Topic :: Software Development :: Embedded Systems',
        'Topic :: System :: Distributed Computing',
    ],
    keywords='quantum computing programming coding language development types dwave ibm azure',
    project_urls={
        "Bug Tracker": "https://github.com/voya-voja/dann5.3/issues",
    },
    packages=['dann5'],
    include_package_data=True,
    # The modules are named by pattern, not one by one: a new Python version
    # or platform then needs no edit here. scripts/stage-modules empties
    # dann5/ of modules before it copies the current build in, so a wheel
    # never carries a module from a build other than its own.
    package_data={
        'dann5': ['*.pyd', '*.so', '*.dylib'],
    },
    distclass=BinaryDistribution,
    install_requires=['pybind11'],
    python_requires=">=3.10",
)
