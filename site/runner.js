// Runs a finished program away from the page, so that one that never ends can be stopped.
onmessage = async ({ data }) => {
  let printed = "";
  try {
    const { instance } = await WebAssembly.instantiate(data, { env: { putchar: (c) => { if (printed.length < 4000) printed += String.fromCharCode(c & 255); return c; } } });
    postMessage({ value: instance.exports.main(1), printed });
  } catch (error) {
    const why = /divide by zero|division by zero/i.test(error.message) ? "It divided by zero" : /stack|recursion/i.test(error.message) ? "It called itself too many times" : /overflow|unrepresentable/i.test(error.message) ? "A division gave a number that's too big" : "It stopped with an error";
    postMessage({ why, printed });
  }
};
