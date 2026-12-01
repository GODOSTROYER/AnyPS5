#include "SceTypes.hpp"
#include "prx/libc/include/General.hpp"
#include "prx/libc/include/GuestErrno.hpp"
#include "prx/libkernel/Semaphore/include/Ksem.hpp"
#include "prx/libkernel_sys/include/Api.hpp"
#include <cstdint>

namespace {

constexpr int GuestEinval = 22;
constexpr int GuestOCreat = 0x0200;
constexpr int GuestOExcl = 0x0800;

int Fail(int error) {
    *__error_nid_postfix() = error;
    return -1;
}

}

extern "C" {

int APS5_VABI ksem_open_nid_postfix(std::intptr_t* idp, const char* name, int flags, std::uint16_t mode, unsigned int value) {
    if ((flags & ~(GuestOCreat | GuestOExcl)) != 0) return Fail(GuestEinval);
    const int error = KsemOpenNamed_nid_no_patch(idp, name, flags, mode, value);
    return error == 0 ? 0 : Fail(error);
}

int APS5_VABI ksem_unlink_nid_postfix(const char* name) {
    const int error = KsemUnlinkNamed_nid_no_patch(name);
    return error == 0 ? 0 : Fail(error);
}

int APS5_VABI ksem_close_nid_postfix(std::intptr_t id) {
    if (const int error = KsemCloseNamedCheck_nid_no_patch(id)) return Fail(error);
    return close_nid_postfix(static_cast<int>(id));
}

}
