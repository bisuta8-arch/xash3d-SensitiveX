APPNAME = 'SensitiveX'
VERSION = '0.1.0-dev'


def configure(conf):
    conf.load('compiler_cxx')

    if conf.env.CXX_NAME == 'msvc':
        cxx20_flags = ['/std:c++20', '/Zc:__cplusplus']
    else:
        cxx20_flags = ['-std=c++20']

    conf.check_cxx(
        fragment='''#if __cplusplus < 202002L
#error C++20 is required
#endif
int main() { return 0; }
''',
        cxxflags=cxx20_flags,
        mandatory=True,
        msg='Checking for C++20 compiler support'
    )

    conf.env.append_value('CXXFLAGS', cxx20_flags)


def build(bld):
    bld.stlib(
        target='sx_foundation',
        source='engine/foundation/foundation.cpp',
        includes='engine'
    )

    bld.program(
        target='test_foundation',
        source='tests/foundation/test_foundation.cpp',
        includes='engine',
        use='sx_foundation'
    )
