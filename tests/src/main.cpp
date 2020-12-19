
#include <ufsel/bit.hpp>

int main(int argc, char** argv) {
	using namespace ufsel;
	std::uint32_t reg = 789;
	bit::sliceable_with_deffered_writeback sliceable(reg);

	sliceable[13_to, 4] = 11;


	return 1;
}