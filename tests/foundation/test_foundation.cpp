#include "foundation/foundation.hpp"

int main()
{
    return sx::foundation::version() == "0.1.0-dev" ? 0 : 1;
}
