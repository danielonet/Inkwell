/* Rez: resources in the classic format, told from R by the contents. */
#include <Types.r>

resource 'STR ' (128, "Greeting") {
	"Hello from Rez"
};

type 'LIST' {
	integer = 42;
	string;
};
