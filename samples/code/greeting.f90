! A small Fortran sample for trying out the colors.
program greeting
  implicit none
  character(len=20) :: names(3)
  integer :: i, count
  real :: total
  logical :: loud

  names = [character(len=20) :: 'one', 'two', 'three']
  count = 0
  total = 0.5
  loud = .true.

  do i = 1, 3
    count = count + 1
    if (loud .and. i > 1) then
      print *, 'Hello, ', trim(names(i)), '! (greeting number ', count, ')'
    else
      print *, "Hello, Haiku"
    end if
    total = total + 1.5e0
  end do
end program greeting
