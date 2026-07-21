#include <string>

#ifndef EDULCNI_VIS
#define EDULCNI_VIS(...) ((void)0)
#endif

#ifndef EDULCNI_STEP
#define EDULCNI_STEP(...) ((void)0)
#endif

int main() {
    const int answer = 42;
    EDULCNI_VIS(edulcni::live::value("bootstrap.answer", answer));
    EDULCNI_STEP("bootstrap");
    return answer == 42 ? 0 : 1;
}
