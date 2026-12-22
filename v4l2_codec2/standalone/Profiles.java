import android.media.MediaCodecInfo;
import android.media.MediaCodecList;
import java.util.TreeSet;

public class Profiles {
    public static void main(String[] args) {
        String target = "c2.v4l2.hevc.decoder";
        boolean found = false;
        boolean hdr = false;
        for (MediaCodecInfo codec : new MediaCodecList(MediaCodecList.ALL_CODECS).getCodecInfos()) {
            String name = codec.getName();
            if (!name.equals(target) && !name.equals(target + ".secure")) continue;
            TreeSet<Integer> profiles = new TreeSet<>();
            for (MediaCodecInfo.CodecProfileLevel entry :
                    codec.getCapabilitiesForType("video/hevc").profileLevels) {
                profiles.add(entry.profile);
            }
            System.out.println(name + " profiles=" + profiles);
            if (name.equals(target)) {
                found = true;
                hdr = profiles.contains(MediaCodecInfo.CodecProfileLevel.HEVCProfileMain10HDR10);
            }
        }
        if (!found || (args.length > 0 && !hdr)) System.exit(1);
    }
}
