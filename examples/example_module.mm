export module Math;
import module Test;
import module Another;
@define X 4

template<T: std.integral, U: std.integral>
proc sealed(mut x: T, y: U) -> I32 {
    x += 2;
    return x + y;
}

export proc add(x: I32, y: I32) -> I32 {
    return sealed(X, y);
};