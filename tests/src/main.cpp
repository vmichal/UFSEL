
#include <ufsel/bit.hpp>
#include <iostream>

int main(int argc, char** argv) {

	std::uint32_t reg = 789;
	ufsel::bit::sliceable_with_deffered_writeback sliceable(reg);

	sliceable[13_to, 4] = 11;


	return 1;
}