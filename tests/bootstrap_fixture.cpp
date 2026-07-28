#include <string>
#include <vector>

#ifndef EDULCNI_VIS
#define EDULCNI_VIS(...) ((void)0)
#endif

#ifndef EDULCNI_STEP
#define EDULCNI_STEP(...) ((void)0)
#endif

#ifndef EDULCNI_PTR
#define EDULCNI_PTR(name, object, initial) auto name = (initial)
#endif

int main() {
    const int answer = 42;
    std::vector<int> values{1, 2, 3};
    EDULCNI_PTR(cursor, values, 0);
    ++cursor;
    EDULCNI_VIS(edulcni::live::value("bootstrap.answer", answer));
    EDULCNI_STEP("bootstrap");
    return answer == 42 && static_cast<int>(cursor) == 1 ? 0 : 1;
}
