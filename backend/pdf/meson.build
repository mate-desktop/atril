pdf_sources = [
    'ev-poppler.cc',
    'ev-poppler.h'
]

pdf_deps = [
    gtk,
    xml,
    poppler,
]

pdf_module = shared_module(
    'pdfdocument',
    pdf_sources,
    link_with: [libdocument],
    link_args: ['-Wl,-Bsymbolic', '-Wl,-z,relro', '-Wl,-z,now'],
    include_directories: include_dirs,
    dependencies: pdf_deps,
    install: true,
    install_dir: backendsdir,
)

test_ev_poppler = executable(
    'test-ev-poppler',
    'test-ev-poppler.c',
    dependencies: [libdocument_dep, cairo, gtk],
    include_directories: include_dirs,
    c_args: [
        '-DATRIL_COMPILATION',
        '-DPDF_BACKEND_PATH="@0@"'.format(pdf_module.full_path()),
    ],
)

test('test-ev-poppler', test_ev_poppler, depends: pdf_module)

i18n.merge_file(
  input: 'pdfdocument.atril-backend.desktop.in',
  output: 'pdfdocument.atril-backend',
  type: 'desktop',
  po_dir: po_dir,
  install: true,
  install_dir: backendsdir,
)
