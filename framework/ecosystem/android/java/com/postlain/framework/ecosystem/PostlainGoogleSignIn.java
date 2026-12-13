package com.postlain.framework.ecosystem;

import android.app.Activity;
import android.os.CancellationSignal;
import androidx.credentials.Credential;
import androidx.credentials.CredentialManager;
import androidx.credentials.GetCredentialRequest;
import androidx.credentials.GetCredentialResponse;
import androidx.credentials.CustomCredential;
import androidx.credentials.exceptions.GetCredentialException;
import androidx.credentials.CredentialManagerCallback;
import com.google.android.libraries.identity.googleid.GetGoogleIdOption;
import com.google.android.libraries.identity.googleid.GoogleIdTokenCredential;

import java.util.concurrent.Executor;

/**
 * Host-owned Credential Manager with a native Google account chooser.
 * Valid ID tokens are sent ONLY to the approved POSTLAIN backend through a
 * caller-owned secure transport. This does not create an account locally.
 *
 * Required Gradle dependencies (host-owned): androidx.credentials:credentials,
 * credentials-play-services-auth, googleid. No hardcoded OAuth secrets.
 */
public final class PostlainGoogleSignIn {
  public interface Backend {
    void verifyGoogleIdToken(String token, String avatarUri, Result result);
  }
  public interface Result {
    void success(String serverSessionProof);
    void error(int code);
  }
  private PostlainGoogleSignIn() {}
  public static void begin(Activity activity, String serverClientId,
                           String freshNonce, Executor callbackExecutor,
                           Backend backend, Result result) {
    if(activity==null||serverClientId==null||serverClientId.isEmpty()||
       freshNonce==null||freshNonce.isEmpty()||callbackExecutor==null||
       backend==null||result==null)throw new IllegalArgumentException();
    GetGoogleIdOption option=new GetGoogleIdOption.Builder()
       .setServerClientId(serverClientId)
       .setNonce(freshNonce)
       .setFilterByAuthorizedAccounts(false)
       .build();
    GetCredentialRequest request=new GetCredentialRequest.Builder()
       .addCredentialOption(option).build();
    CredentialManager.create(activity).getCredentialAsync(
       activity,request,new CancellationSignal(),callbackExecutor,
       new CredentialManagerCallback<GetCredentialResponse,GetCredentialException>() {
         @Override public void onResult(GetCredentialResponse response) {
           Credential credential=response.getCredential();
           if(!(credential instanceof CustomCredential)||
              !GoogleIdTokenCredential.TYPE_GOOGLE_ID_TOKEN_CREDENTIAL.equals(
                 ((CustomCredential)credential).getType())){
             result.error(1);return;
           }
           try {
             GoogleIdTokenCredential google=GoogleIdTokenCredential.createFrom(
               ((CustomCredential)credential).getData());
             // OIDC/JWT verification (iss/aud/exp/nonce/keys) is backend-only.
             backend.verifyGoogleIdToken(google.getIdToken(),google.getProfilePictureUri()==null?"":google.getProfilePictureUri().toString(),result);
           }catch(RuntimeException e){result.error(2);}
         }
         @Override public void onError(GetCredentialException e) {
           result.error(3);
         }
       });
  }
}
