class Pitchshifter < Formula
  desc "Virtual vocal effects pedal inspired by the DigiTech Vocal 300"
  homepage "https://github.com/bacteriafield/pitchshifter"
  url "https://github.com/bacteriafield/pitchshifter/releases/download/v@VERSION@/pitchshifter-macos-arm64.tar.gz"
  sha256 "@SHA256_MACOS@"
  license "MIT"

  depends_on arch: :arm64
  depends_on :macos
  depends_on "portaudio"
  depends_on "qt"

  def install
    prefix.install Dir["*"]
  end

  test do
    assert_predicate bin/"PitchShifter", :executable?
    assert_predicate bin/"pitchshifter-gui", :executable?
  end
end
