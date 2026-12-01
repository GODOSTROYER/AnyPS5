#ifndef CORE_LIBS_PRX_LIBKERNEL_SEMAPHORE_KSEM_HPP
#define CORE_LIBS_PRX_LIBKERNEL_SEMAPHORE_KSEM_HPP

#include <cstdint>

bool IsKsemDescriptor(int descriptor);
void DuplicateKsemDescriptor(int from, int to);

#ifdef ANYPS5_KSEM_TESTING
extern "C" unsigned KsemWaiterCountForTests_nid_no_patch(std::intptr_t id);
extern "C" void KsemAfterFindForTests_nid_no_patch(void (*hook)(std::intptr_t id));
#endif

struct FileStat;
extern "C" bool IsKsemDescriptor_nid_no_patch(int descriptor);
bool KsemStat(int descriptor, FileStat& status);
bool KsemChangeMode(int descriptor, std::uint16_t mode);

extern "C" int KsemOpenNamed_nid_no_patch(std::intptr_t* idp, const char* name, int flags, std::uint16_t mode, unsigned int value);
extern "C" int KsemUnlinkNamed_nid_no_patch(const char* name);
extern "C" int KsemCloseNamedCheck_nid_no_patch(std::intptr_t id);

#endif
