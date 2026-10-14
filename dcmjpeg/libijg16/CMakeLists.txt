# Force MSVC 2010 to compile these C99-style sources as C++.
if(MSVC AND MSVC_VERSION LESS 1800)
  file(GLOB IJG16_VS2010_CXX_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
  set_source_files_properties(${IJG16_VS2010_CXX_SOURCES} PROPERTIES LANGUAGE CXX)
  set_source_files_properties(${IJG16_VS2010_CXX_SOURCES} PROPERTIES COMPILE_DEFINITIONS "snprintf=_snprintf")
endif()

# create library from source files
DCMTK_ADD_LIBRARY(ijg16
  jcapimin.c
  jcapistd.c
  jcarith.c
  jccoefct.c
  jccolor.c
  jcdctmgr.c
  jcdiffct.c
  jchuff.c
  jcinit.c
  jclhuff.c
  jclossls.c
  jclossy.c
  jcmainct.c
  jcmarker.c
  jcmaster.c
  jcodec.c
  jcomapi.c
  jcparam.c
  jcphuff.c
  jcpred.c
  jcprepct.c
  jcsample.c
  jcscale.c
  jcshuff.c
  jctrans.c
  jdapimin.c
  jdapistd.c
  jdarith.c
  jdatadst.c
  jdatasrc.c
  jdcoefct.c
  jdcolor.c
  jddctmgr.c
  jddiffct.c
  jdhuff.c
  jdinput.c
  jdlhuff.c
  jdlossls.c
  jdlossy.c
  jdmainct.c
  jdmarker.c
  jdmaster.c
  jdmerge.c
  jdphuff.c
  jdpostct.c
  jdpred.c
  jdsample.c
  jdscale.c
  jdshuff.c
  jdtrans.c
  jerror.c
  jfdctflt.c
  jfdctfst.c
  jfdctint.c
  jidctflt.c
  jidctfst.c
  jidctint.c
  jidctred.c
  jmemmgr.c
  jmemnobs.c
  jquant1.c
  jquant2.c
  jutils.c
)
