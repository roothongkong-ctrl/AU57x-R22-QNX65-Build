FROM r460-rust-source:locked AS rust
FROM qnx65-armv7-toolchain:8.5
COPY --from=rust /opt/rustup /opt/rustup
COPY --from=rust /opt/cargo /opt/cargo
COPY --from=rust /opt/rust /opt/rust
ENV RUSTUP_HOME=/opt/rustup CARGO_HOME=/opt/cargo PATH=/opt/cargo/bin:${PATH}
RUN cd /opt/rust/shim && arm-unknown-nto-qnx6.5.0eabi-gcc -c unwind_shim.c -o unwind_shim.o && arm-unknown-nto-qnx6.5.0eabi-ar rcs libqnxunwind.a unwind_shim.o
